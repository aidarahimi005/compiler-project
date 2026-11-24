
#ifndef TOKEN_H
#define TOKEN_H

#include <stddef.h>

typedef enum {
    /* Special */
    TOK_EOF,
    TOK_INVALID,

    /* Identifiers and literals */
    TOK_IDENTIFIER,
    TOK_INT_LITERAL,
    TOK_CHAR_LITERAL,
    TOK_STRING_LITERAL,

    /* Keywords */
    TOK_KW_ARRAY,
    TOK_KW_BOOLEAN,
    TOK_KW_CHAR,
    TOK_KW_ELSE,
    TOK_KW_FALSE,
    TOK_KW_FOR,
    TOK_KW_FUNCTION,
    TOK_KW_IF,
    TOK_KW_INTEGER,
    TOK_KW_PRINT,
    TOK_KW_RETURN,
    TOK_KW_STRING,
    TOK_KW_TRUE,
    TOK_KW_VOID,
    TOK_KW_WHILE,

    /* Operators */
    TOK_INCREMENT,      // ++
    TOK_DECREMENT,      // --
    TOK_LESS_EQUAL,     // <=
    TOK_GREATER_EQUAL,  // >=
    TOK_EQUAL,          // ==
    TOK_NOT_EQUAL,      // !=
    TOK_AND,            // &&
    TOK_OR,             // ||

    TOK_POWER,          // ^
    TOK_MULTIPLY,       // *
    TOK_DIVIDE,         // /
    TOK_MODULO,         // %
    TOK_PLUS,           // +
    TOK_MINUS,          // -
    TOK_LESS,           // <
    TOK_GREATER,        // >
    TOK_NOT,            // !
    TOK_ASSIGN,         // =

    /* Punctuation */
    TOK_LPAREN,         // (
    TOK_RPAREN,         // )
    TOK_LBRACKET,       // [
    TOK_RBRACKET,       // ]
    TOK_LBRACE,         // {
    TOK_RBRACE,         // }
    TOK_SEMICOLON,      // ;
    TOK_COMMA,          // ,
    TOK_COLON           // :

} TokenType;

typedef struct {
    TokenType type;

    size_t start;
    size_t end;

    int line;
    int column;

} Token;

typedef struct {
    Token *items;
    size_t count;
    size_t capacity;
} TokenArray;

void token_array_init(TokenArray *array);
int token_array_add(TokenArray *array, Token token);
const char *token_type_name(TokenType type);
void token_array_free(TokenArray *array);

#endif
