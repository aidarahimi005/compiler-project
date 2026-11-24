#include<token.h>

#include<stdlib.h>

void token_array_init(TokenArray *array)
{
    array->items = NULL;
    array->count = 0;
    array->capacity = 0;

}

int token_array_add(TokenArray *array, Token token)
{
    if (array->count == array->capacity) {
        size_t new_capacity;

        if (array->capacity == 0) {
            new_capacity = 8;
        }
        else {
            new_capacity = array->capacity * 2;
        }

        Token *new_items= realloc(array->items , new_capacity * sizeof(Token));

        if(new_items==NULL){
            return 0;
        }

        array->items = new_items;
        array->capacity = new_capacity;
    }

    array->items[array->count] = token;
    array->count++;

    return 1;

}

/*
 * Return the textual name of a token type.
 */
const char *token_type_name(TokenType type)
{
    switch (type) {
        case TOK_EOF: return "EOF";
        case TOK_INVALID: return "INVALID";

        case TOK_IDENTIFIER: return "IDENTIFIER";
        case TOK_INT_LITERAL: return "INT_LITERAL";
        case TOK_CHAR_LITERAL: return "CHAR_LITERAL";
        case TOK_STRING_LITERAL: return "STRING_LITERAL";

        case TOK_KW_ARRAY: return "KW_ARRAY";
        case TOK_KW_BOOLEAN: return "KW_BOOLEAN";
        case TOK_KW_CHAR: return "KW_CHAR";
        case TOK_KW_ELSE: return "KW_ELSE";
        case TOK_KW_FALSE: return "KW_FALSE";
        case TOK_KW_FOR: return "KW_FOR";
        case TOK_KW_FUNCTION: return "KW_FUNCTION";
        case TOK_KW_IF: return "KW_IF";
        case TOK_KW_INTEGER: return "KW_INTEGER";
        case TOK_KW_PRINT: return "KW_PRINT";
        case TOK_KW_RETURN: return "KW_RETURN";
        case TOK_KW_STRING: return "KW_STRING";
        case TOK_KW_TRUE: return "KW_TRUE";
        case TOK_KW_VOID: return "KW_VOID";
        case TOK_KW_WHILE: return "KW_WHILE";

        case TOK_INCREMENT: return "INCREMENT";
        case TOK_DECREMENT: return "DECREMENT";
        case TOK_LESS_EQUAL: return "LESS_EQUAL";
        case TOK_GREATER_EQUAL: return "GREATER_EQUAL";
        case TOK_EQUAL: return "EQUAL";
        case TOK_NOT_EQUAL: return "NOT_EQUAL";
        case TOK_AND: return "AND";
        case TOK_OR: return "OR";
        case TOK_POWER: return "POWER";
        case TOK_MULTIPLY: return "MULTIPLY";
        case TOK_DIVIDE: return "DIVIDE";
        case TOK_MODULO: return "MODULO";
        case TOK_PLUS: return "PLUS";
        case TOK_MINUS: return "MINUS";
        case TOK_LESS: return "LESS";
        case TOK_GREATER: return "GREATER";
        case TOK_NOT: return "NOT";
        case TOK_ASSIGN: return "ASSIGN";

        case TOK_LPAREN: return "LPAREN";
        case TOK_RPAREN: return "RPAREN";
        case TOK_LBRACKET: return "LBRACKET";
        case TOK_RBRACKET: return "RBRACKET";
        case TOK_LBRACE: return "LBRACE";
        case TOK_RBRACE: return "RBRACE";
        case TOK_SEMICOLON: return "SEMICOLON";
        case TOK_COMMA: return "COMMA";
        case TOK_COLON: return "COLON";

        default: return "UNKNOWN";
    }
}

void token_array_free(TokenArray *array)
{
   free(array->items);

    array->items = NULL;
    array->count = 0;
    array->capacity = 0;
}