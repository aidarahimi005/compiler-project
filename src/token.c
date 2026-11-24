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

void token_array_free(TokenArray *array)
{
   free(array->items);

    array->items = NULL;
    array->count = 0;
    array->capacity = 0;
}