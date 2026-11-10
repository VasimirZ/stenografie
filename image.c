#include "image.h"
#include <stdio.h>


unsigned long bytes_to_32bit(const unsigned char* bytes){
    unsigned long number;
    number = ((unsigned long)bytes[0] | 
    (unsigned long)bytes[1] << 8 | 
    (unsigned long)bytes[2] << 16 | 
    (unsigned long)bytes[3] << 24);
    return number;
}

int img_load(char* name, Image* image){
    unsigned char bftype[] = {0,0};
    FILE* f = fopen(name, "rb");
    
    if (f == NULL) return 1;

    if (fread(bftype, sizeof(char), 2, f) != 2 || bftype[0] != 'B' || bftype[1] != 'M') {
        fclose(f);
        return 2;
    }

    return 0;
}
