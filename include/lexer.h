
#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>

#include <source.h>
#include <token.h>
#include <lexer_regex.h>

typedef struct {
    const SourceFile *source;
    TokenArray *tokens;

    size_t position;
    int line;
    int column;

    LexerRegex regexes[REGEX_COUNT];
} Lexer;

int lexer_tokenize(const SourceFile *source, TokenArray *tokens);

#endif
