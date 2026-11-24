#ifndef SOURCE_H
#define SOURCE_H

#include<stddef.h>

typedef struct {
    char *content;
    size_t length;
} SourceFile;

int source_load(SourceFile *source,const char *path);
void source_free(SourceFile *source);

#endif