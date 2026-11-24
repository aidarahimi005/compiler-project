#include<source.h>

#include<stdio.h>
#include<stdlib.h>

int source_load(SourceFile *source,const char *path)
{
    FILE *file=fopen(path,"rb");
    
    if (file==NULL)
    return 0;

    if (fseek(file,0,SEEK_END)!=0 ){
        fclose(file);
        return 0;
    }

    long file_size=ftell(file);
    
    if (file_size < 0){
        fclose(file);
        return 0;
    }

    rewind(file);

    source->content=malloc((size_t)file_size + 1);

    if (source->content==NULL){
        fclose(file);
        return 0;
    }

    source->length = fread(source->content,1,(size_t)file_size,file);

    if (ferror(file)){
        free(source->content);
        source->content=NULL;
        source->length=0;
        fclose(file);
        return 0;
    }
    source->content[source->length]= '\0';
    
    fclose(file);
    return 1;
}

void source_free(SourceFile *source)
{
    free(source->content);
    
    source->content=NULL;
     source->length=0;

}
