
#include "lexer_regex.h"

/*
 * Regular expression patterns for B-Minor tokens.
 */
static const char *patterns[REGEX_COUNT] = {

    /*
     * Identifier:
     * Starts with a letter or underscore.
     * Followed by zero or more letters, digits, or underscores.
     * Examples: x, count, _value, number123
     */
    [REGEX_IDENTIFIER] = "([A-Za-z]|_)([A-Za-z]|[0-9]|_)*",

    /*
     * Integer literal:
     * One or more decimal digits.
     * Examples: 0, 123, 98765
     */
    [REGEX_INTEGER] = "[0-9]+",

    /*
     * String literal:
     * Starts and ends with double quotes.
     * Allows escaped characters using backslash.
     * Does not allow unescaped quotes or newlines inside.
     * Examples: "hello", "hello\nworld"
     */
    [REGEX_STRING] = "\"([^\"\\\\\r\n]|\\\\[^\r\n])*\"",

    /*
     * Character literal:
     * Contains exactly one character or one escaped character.
     * Starts and ends with single quotes.
     * Examples: 'a', '7', '\n'
     */
    [REGEX_CHARACTER] = "'([^'\\\\\r\n]|\\\\[^\r\n])'",

    /*
     * Whitespace:
     * One or more spaces, tabs, carriage returns, or newlines.
     */
    [REGEX_WHITESPACE] = "[ \t\r\n]+",

    /*
     * Line comment:
     * Starts with // and continues until the end of the line.
     */
    [REGEX_LINE_COMMENT] = "//[^\r\n]*",

    /*
     * Block comment:
     * Starts with a slash followed by an asterisk.
     * Allows any content between the delimiters.
     */
    [REGEX_BLOCK_COMMENT] = "/\\*([^*]|\\*+[^*/])*\\*+/"
};

/*
 * Compile all regular expression patterns.
 * Returns 1 on success and 0 on failure.
 */
int lexer_regex_init(LexerRegex regexes[])
{
    for (int i = 0; i < REGEX_COUNT; i++) {

        int result = regcomp(
            &regexes[i].compiled,
            patterns[i],
            REG_EXTENDED
        );

        if (result != 0) {

            /* Release previously compiled patterns. */
            for (int j = 0; j < i; j++) {
                regfree(&regexes[j].compiled);
            }

            return 0;
        }
    }

    return 1;
}

/*
 * Release all compiled regular expressions.
 */
void lexer_regex_free(LexerRegex regexes[])
{
    for (int i = 0; i < REGEX_COUNT; i++) {
        regfree(&regexes[i].compiled);
    }
}
