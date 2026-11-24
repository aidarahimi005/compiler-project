
#ifndef LEXER_REGEX_H
#define LEXER_REGEX_H

#include <regex.h>

typedef enum {
    REGEX_IDENTIFIER,
    REGEX_INTEGER,
    REGEX_STRING,
    REGEX_CHARACTER,
    REGEX_WHITESPACE,
    REGEX_LINE_COMMENT,
    REGEX_BLOCK_COMMENT,
    REGEX_COUNT
} RegexType;

typedef struct {
    regex_t compiled;
} LexerRegex;

int lexer_regex_init(LexerRegex regexes[]);
void lexer_regex_free(LexerRegex regexes[]);

#endif
