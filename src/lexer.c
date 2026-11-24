#include <string.h>
#include "lexer.h"

/*
 * Advance the Lexer by the given number of characters.
 * Update the current position, line, and column.
 */
static void lexer_advance(Lexer *lexer, size_t count)
{
    /* Calculate the position after consuming count characters. */
    size_t end = lexer->position + count;

    while (lexer->position < end) {

        /* Read the character at the current position. */
        char current = lexer->source->content[lexer->position];

        /* Handle Windows line endings: \r\n */
        if (current == '\r') {
            lexer->position++;

            /* Skip \n if it follows \r within this advance operation. */
            if (lexer->position < end &&
                lexer->source->content[lexer->position] == '\n') {
                lexer->position++;
            }

            lexer->line++;
            lexer->column = 1;
        }

        /* Handle Unix line endings: \n */
        else if (current == '\n') {
            lexer->position++;
            lexer->line++;
            lexer->column = 1;
        }

        /* Handle ordinary characters. */
        else {
            lexer->position++;
            lexer->column++;
        }
    }
}

/*
 * Match a compiled regex at the current source position.
 * Returns 1 if a match is found, otherwise returns 0.
 */
static int lexer_match(
    Lexer *lexer,
    RegexType type,
    size_t *match_length
)
{
    /* Get the source text starting at the current position. */
    const char *text =
        lexer->source->content + lexer->position;

    regmatch_t match;

    /* Execute the selected compiled regex. */
    int result = regexec(
        &lexer->regexes[type].compiled,
        text,
        1,
        &match,
        0
    );

    /* Accept only matches that start at the current position. */
    if (result != 0 || match.rm_so != 0) {
        return 0;
    }

    /* Store the number of matched characters. */
    *match_length = (size_t)match.rm_eo;

    return 1;
}

/*
 * Find the longest matching token regex at the current position.
 * Returns 1 if a match is found, otherwise returns 0.
 */
static int lexer_find_longest_match(
    Lexer *lexer,
    RegexType *best_type,
    size_t *best_length
)
{
    /* Initialize the best match length. */
    *best_length = 0;

    /* Check identifier, integer, string, and character patterns. */
    for (int i = REGEX_IDENTIFIER; i <= REGEX_CHARACTER; i++) {

        size_t length = 0;

        /* Check whether the current regex matches. */
        if (lexer_match(lexer, (RegexType)i, &length)) {

            /* Keep the match if it is longer than the previous one. */
            if (length > *best_length) {
                *best_length = length;
                *best_type = (RegexType)i;
            }
        }
    }

    /* Return 1 if at least one match was found. */
    return *best_length > 0;
}

/*
 * Convert an identifier into a keyword if it matches
 * one of the reserved words of B-Minor.
 */
static TokenType lexer_get_keyword_type(
    const char *text,
    size_t length
)
{
    /*
     * Store the reserved keywords and their corresponding
     * token types in a static array.
     */
    static const struct {
        const char *name;
        TokenType type;
    } keywords[] = {
        {"array", TOK_KW_ARRAY},
        {"boolean", TOK_KW_BOOLEAN},
        {"char", TOK_KW_CHAR},
        {"else", TOK_KW_ELSE},
        {"false", TOK_KW_FALSE},
        {"for", TOK_KW_FOR},
        {"function", TOK_KW_FUNCTION},
        {"if", TOK_KW_IF},
        {"integer", TOK_KW_INTEGER},
        {"print", TOK_KW_PRINT},
        {"return", TOK_KW_RETURN},
        {"string", TOK_KW_STRING},
        {"true", TOK_KW_TRUE},
        {"void", TOK_KW_VOID},
        {"while", TOK_KW_WHILE}
    };

    /*
     * Check the identifier against every reserved keyword.
     */
    for (size_t i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++) {

        /*
         * First compare the lengths.
         * Then compare the actual characters.
         */
        if (strlen(keywords[i].name) == length &&
            strncmp(text, keywords[i].name, length) == 0) {

            /* Return the matching keyword token type. */
            return keywords[i].type;
        }
    }

    /*
     * If no keyword matches, the identifier is
     * an ordinary identifier.
     */
    return TOK_IDENTIFIER;
}

/*
 * Check whether an integer literal fits within
 * the maximum supported magnitude.
 */
static int lexer_valid_integer(
    const char *text,
    size_t length
)
{
    /* Maximum allowed integer magnitude. */
    const unsigned long long limit = 9223372036854775808ULL;

    /* Accumulate the integer value digit by digit. */
    unsigned long long value = 0;

    for (size_t i = 0; i < length; i++) {

        /* Convert the current character into a numeric digit. */
        unsigned int digit = (unsigned int)(text[i] - '0');

        /*
         * Check for overflow before multiplying by 10
         * and adding the next digit.
         */
        if (value > (limit - digit) / 10) {
            return 0;
        }

        /* Append the current digit to the accumulated value. */
        value = value * 10 + digit;
    }

    /* The integer is within the allowed magnitude. */
    return 1;
}

/*
 * Count the decoded characters in a string literal.
 * Return 0 if the string exceeds the maximum length.
 */
static int lexer_string_length(
    const char *text,
    size_t length,
    size_t *decoded_length
)
{
    /* Initialize the decoded character count. */
    size_t count = 0;

    /*
     * Skip the opening and closing quotation marks.
     * Process only the characters inside the string.
     */
    for (size_t i = 1; i < length - 1; i++) {

        /*
         * If an escape character is found,
         * skip the next character as part of the same sequence.
         */
        if (text[i] == '\\') {
            i++;
        }

        /* Count one decoded character. */
        count++;

        /* Reject strings longer than 256 characters. */
        if (count > 256) {
            return 0;
        }
    }

    /* Store the final decoded string length. */
    *decoded_length = count;

    return 1;
}

/*
 * Check whether a character literal contains
 * exactly one ASCII character or one escape sequence.
 */
static int lexer_valid_character(
    const char *text,
    size_t length
)
{
    /*
     * A valid character literal must have at least
     * three characters and begin and end with single quotes.
     */
    if (length < 3 ||
        text[0] != '\'' ||
        text[length - 1] != '\'') {
        return 0;
    }

    /*
     * If the character starts with a backslash,
     * it must contain exactly one escaped character.
     */
    if (text[1] == '\\') {
        return length == 4;
    }

    /*
     * Otherwise, the literal must contain exactly
     * one ordinary ASCII character.
     */
    return length == 3 &&
           (unsigned char)text[1] <= 127;
}

/*
 * Create a token using the given type and starting position.
 * The current Lexer position determines the token's end.
 */
static Token lexer_make_token(
    Lexer *lexer,
    TokenType type,
    size_t start,
    int line,
    int column
)
{
    /* Declare a new token. */
    Token token;

    /* Set the token type. */
    token.type = type;

    /* Set the starting position of the token. */
    token.start = start;

    /* Set the ending position of the token. */
    token.end = lexer->position;

    /* Set the line where the token begins. */
    token.line = line;

    /* Set the column where the token begins. */
    token.column = column;

    /* Return the completed token. */
    return token;
}

/*
 * Skip whitespace and comments.
 * Continue until a character that is not ignored is found.
 */
static void lexer_skip_ignored(Lexer *lexer)
{
    /*
     * Continue while there are characters left in the source.
     */
    while (lexer->position < lexer->source->length) {

        /* Store the length of the matched pattern. */
        size_t length = 0;

        /* Check for whitespace characters. */
        if (lexer_match(lexer, REGEX_WHITESPACE, &length)) {

            /* Advance past the matched whitespace. */
            lexer_advance(lexer, length);

            /* Check the next part of the source. */
            continue;
        }

        /* Check for a single-line comment. */
        if (lexer_match(lexer, REGEX_LINE_COMMENT, &length)) {

            /* Advance past the entire comment. */
            lexer_advance(lexer, length);

            continue;
        }

        /* Check for a multi-line comment. */
        if (lexer_match(lexer, REGEX_BLOCK_COMMENT, &length)) {

            /* Advance past the entire comment. */
            lexer_advance(lexer, length);

            continue;
        }

        /* Stop if no ignored pattern matches. */
        break;
    }
}

/*
 * Match the longest operator or punctuation symbol
 * at the current source position.
 */
static int lexer_match_operator(
    Lexer *lexer,
    TokenType *type,
    size_t *length
)
{
    /*
     * Store all operators and punctuation symbols
     * with their corresponding token types.
     */
    static const struct {
        const char *symbol;
        TokenType type;
    } operators[] = {
        /* Two-character operators. */
        {"++", TOK_INCREMENT},
        {"--", TOK_DECREMENT},
        {"<=", TOK_LESS_EQUAL},
        {">=", TOK_GREATER_EQUAL},
        {"==", TOK_EQUAL},
        {"!=", TOK_NOT_EQUAL},
        {"&&", TOK_AND},
        {"||", TOK_OR},

        /* One-character operators. */
        {"^", TOK_POWER},
        {"*", TOK_MULTIPLY},
        {"/", TOK_DIVIDE},
        {"%", TOK_MODULO},
        {"+", TOK_PLUS},
        {"-", TOK_MINUS},
        {"<", TOK_LESS},
        {">", TOK_GREATER},
        {"!", TOK_NOT},
        {"=", TOK_ASSIGN},

        /* Punctuation symbols. */
        {"(", TOK_LPAREN},
        {")", TOK_RPAREN},
        {"[", TOK_LBRACKET},
        {"]", TOK_RBRACKET},
        {"{", TOK_LBRACE},
        {"}", TOK_RBRACE},
        {";", TOK_SEMICOLON},
        {",", TOK_COMMA},
        {":", TOK_COLON}
    };

    /* Get the source text starting at the current position. */
    const char *text =
        lexer->source->content + lexer->position;

    /* Store the length of the longest matching symbol. */
    size_t best_length = 0;

    /*
     * Check every operator and punctuation symbol.
     */
    for (size_t i = 0; i < sizeof(operators) / sizeof(operators[0]); i++) {

        /* Get the length of the current symbol. */
        size_t current_length = strlen(operators[i].symbol);

        /*
         * Check that:
         * 1. The current symbol is longer than the previous match.
         * 2. It does not exceed the remaining source length.
         * 3. Its characters match the source text.
         */
        if (current_length > best_length &&
            current_length <= lexer->source->length - lexer->position &&
            strncmp(text, operators[i].symbol, current_length) == 0) {

            /* Save the new longest match. */
            best_length = current_length;

            /* Save the corresponding token type. */
            *type = operators[i].type;
        }
    }

    /* Return the length of the matched symbol. */
    *length = best_length;

    /* Return 1 if a symbol was found, otherwise return 0. */
    return best_length > 0;
}

/*
 * Consume an invalid or incomplete string or character literal.
 * Return the consumed text as an invalid token.
 */
static Token lexer_invalid_quoted_token(
    Lexer *lexer,
    char quote,
    size_t start,
    int line,
    int column
)
{
    /* Consume the opening quotation mark. */
    lexer_advance(lexer, 1);

    /*
     * Continue until the end of the source or until
     * a line break or null character is encountered.
     */
    while (lexer->position < lexer->source->length) {

        /* Get the current source character. */
        char current = lexer->source->content[lexer->position];

        /* Stop at a line break or null character. */
        if (current == '\r' || current == '\n' || current == '\0') {
            break;
        }

        /*
         * If an escape character is found,
         * consume it and the following character together.
         */
        if (current == '\\') {

            /* Consume the backslash. */
            lexer_advance(lexer, 1);

            /*
             * Consume the escaped character if it exists
             * and is not a line break.
             */
            if (lexer->position < lexer->source->length &&
                lexer->source->content[lexer->position] != '\r' &&
                lexer->source->content[lexer->position] != '\n') {

                lexer_advance(lexer, 1);
            }

            continue;
        }

        /* Consume the current character. */
        lexer_advance(lexer, 1);

        /*
         * Stop after consuming the matching closing
         * quotation mark.
         */
        if (current == quote) {
            break;
        }
    }

    /* Create and return an invalid token. */
    return lexer_make_token(
        lexer, TOK_INVALID, start, line, column
    );
}
/*
 * Produce and return the next token from the source.
 */
static Token lexer_next_token(Lexer *lexer)
{
    /* Skip whitespace and comments before reading a token. */
    lexer_skip_ignored(lexer);

    /* Save the starting position of the next token. */
    size_t start = lexer->position;
    int line = lexer->line;
    int column = lexer->column;

    /* Return an EOF token if the end of the source is reached. */
    if (start >= lexer->source->length) {
        return lexer_make_token(
            lexer, TOK_EOF, start, line, column
        );
    }

    /* Read the current character. */
    char current = lexer->source->content[start];

    /*
     * Treat an embedded null byte as an invalid token.
     * This also prevents regex matching from stopping
     * unexpectedly at a null byte.
     */
    if (current == '\0') {
        lexer_advance(lexer, 1);

        return lexer_make_token(
            lexer, TOK_INVALID, start, line, column
        );
    }

    /*
     * Check for an unterminated block comment.
     * A block comment starts with slash-star.
     */
    if (current == '/' &&
        start + 1 < lexer->source->length &&
        lexer->source->content[start + 1] == '*') {

        size_t length = 0;

        /*
         * If no complete block comment is matched,
         * consume the remaining source as an invalid token.
         */
        if (!lexer_match(lexer, REGEX_BLOCK_COMMENT, &length)) {

            lexer_advance(
                lexer,
                lexer->source->length - lexer->position
            );

            return lexer_make_token(
                lexer, TOK_INVALID, start, line, column
            );
        }
    }

    /*
     * Check string and character literals.
     * If a quoted literal is incomplete or invalid,
     * consume it and return an invalid token.
     */
    if (current == '"' || current == '\'') {

        size_t length = 0;

        /* Select the appropriate regular expression. */
        RegexType type = current == '"'
            ? REGEX_STRING
            : REGEX_CHARACTER;

        /* Check whether the quoted literal is valid. */
        if (!lexer_match(lexer, type, &length)) {

            return lexer_invalid_quoted_token(
                lexer, current, start, line, column
            );
        }
    }

    /*
     * Try to match an identifier, integer,
     * string, or character literal.
     */
    RegexType regex_type;
    size_t length = 0;

    if (lexer_find_longest_match(
            lexer, &regex_type, &length)) {

        /* Store the resulting token type. */
        TokenType type;

        /*
         * Determine the token type based on
         * the regular expression that matched.
         */
        switch (regex_type) {

            /* Identifier or reserved keyword. */
            case REGEX_IDENTIFIER:

                /* Reject identifiers longer than 256 characters. */
                if (length > 256) {
                    type = TOK_INVALID;
                } else {

                    /* Check whether the identifier is a keyword. */
                    type = lexer_get_keyword_type(
                        lexer->source->content + start,
                        length
                    );
                }

                break;

            /* Integer literal. */
            case REGEX_INTEGER:

                /*
                 * Check whether the integer value
                 * is within the supported magnitude.
                 */
                type = lexer_valid_integer(
                    lexer->source->content + start,
                    length
                ) ? TOK_INT_LITERAL : TOK_INVALID;

                break;

            /* String literal. */
            case REGEX_STRING: {
                size_t decoded_length = 0;

                /*
                 * Check the decoded string length.
                 * Reject strings longer than 256 characters.
                 */
                type = lexer_string_length(
                    lexer->source->content + start,
                    length,
                    &decoded_length
                ) ? TOK_STRING_LITERAL : TOK_INVALID;

                break;
            }

            /* Character literal. */
            case REGEX_CHARACTER:

                /* Check whether the character literal is valid. */
                type = lexer_valid_character(
                    lexer->source->content + start,
                    length
                ) ? TOK_CHAR_LITERAL : TOK_INVALID;

                break;

            /* Handle unexpected regex types. */
            default:
                type = TOK_INVALID;
                break;
        }

        /* Advance past the matched literal or identifier. */
        lexer_advance(lexer, length);

        /* Create and return the recognized token. */
        return lexer_make_token(
            lexer, type, start, line, column
        );
    }

    /*
     * If no literal or identifier matched,
     * try to match an operator or punctuation symbol.
     */
    TokenType operator_type;
    size_t operator_length = 0;

    if (lexer_match_operator(
            lexer, &operator_type, &operator_length)) {

        /* Advance past the matched operator or symbol. */
        lexer_advance(lexer, operator_length);

        /* Create and return the operator token. */
        return lexer_make_token(
            lexer, operator_type, start, line, column
        );
    }

    /*
     * If no valid token was found,
     * consume one character and return an invalid token.
     */
    lexer_advance(lexer, 1);

    return lexer_make_token(
        lexer, TOK_INVALID, start, line, column
    );
}

/*
 * Tokenize the entire source file.
 * Store all generated tokens in the given TokenArray.
 */
int lexer_tokenize(
    const SourceFile *source,
    TokenArray *tokens
)
{
    /* Create and initialize the Lexer structure. */
    Lexer lexer = {0};

    /* Set the source file and destination token array. */
    lexer.source = source;
    lexer.tokens = tokens;

    /* Initialize the starting position. */
    lexer.position = 0;
    lexer.line = 1;
    lexer.column = 1;

    /*
     * Compile all regular expressions used by the Lexer.
     * Stop if initialization fails.
     */
    if (!lexer_regex_init(lexer.regexes)) {
        return 0;
    }

    /*
     * Read tokens until the end of the source file.
     */
    while (1) {

        /* Produce the next token. */
        Token token = lexer_next_token(&lexer);

        /*
         * Add the token to the destination array.
         * Stop if memory allocation or insertion fails.
         */
        if (!token_array_add(tokens, token)) {

            /* Release the compiled regular expressions. */
            lexer_regex_free(lexer.regexes);

            return 0;
        }

        /*
         * Stop after adding the EOF token.
         * The EOF token is also stored in the array.
         */
        if (token.type == TOK_EOF) {
            break;
        }
    }

    /* Release all compiled regular expressions. */
    lexer_regex_free(lexer.regexes);

    return 1;
}