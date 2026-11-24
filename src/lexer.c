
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
