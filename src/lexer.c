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
