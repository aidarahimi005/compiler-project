#include "source.h"
#include "token.h"
#include "lexer.h"

#include <stdio.h>

int main(int argc, char *argv[])
{
    /* Check command-line arguments. */
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <source-file>\n", argv[0]);
        return 1;
    }

    /* Load the source file. */
    SourceFile source = {NULL, 0};

    if (!source_load(&source, argv[1])) {
        fprintf(stderr, "Failed to read source file.\n");
        return 1;
    }

    /* Initialize the token array. */
    TokenArray tokens;
    token_array_init(&tokens);

    /* Run the lexer. */
    if (!lexer_tokenize(&source, &tokens)) {
        fprintf(stderr, "Lexer failed.\n");

        token_array_free(&tokens);
        source_free(&source);

        return 1;
    }

    /* Print all generated tokens. */
    for (size_t i = 0; i < tokens.count; i++) {
        Token token = tokens.items[i];

        printf(
            "%-16s Line: %-4d Column: %-4d\n",
            token_type_name(token.type),
            token.line,
            token.column
        );
    }

    /* Count invalid tokens. */
    size_t invalid_count = 0;

    for (size_t i = 0; i < tokens.count; i++) {
        if (tokens.items[i].type == TOK_INVALID) {
            invalid_count++;
        }
    }

    printf("\nTokens: %zu\n", tokens.count - 1);
    printf("Invalid tokens: %zu\n", invalid_count);

    /* Release allocated resources. */
    token_array_free(&tokens);
    source_free(&source);

    return 0;
}