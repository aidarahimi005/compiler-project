#include "source.h"

#include <stdio.h>

int main(int argc, char *argv[])
{
    if (argc != 2){
         fprintf(stderr, "Usage: %s <source-file>\n", argv[0]);
        return 1;
    }

     SourceFile source = {NULL, 0};
     
     if(!source_load(&source,argv[1])){
         fprintf(stderr, "Failed to read source file.\n");
        return 1;
     }

     printf("%s",source.content);

     source_free(&source);

     return 0;
}