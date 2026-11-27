#include "image.h"
#include <stdio.h>


unsigned long bytes_to_long(const unsigned char* bytes, int size){
    int i;
    unsigned long number = 0;
    for (i = size - 1; i >= 0; i--) {
        number = number << 8;
        number = number + (unsigned long)bytes[i];
    }
    return number;
}

unsigned long abs_long(unsigned long number) {
    if (number >= 0x80000000UL) { 
        return (~number + 1) & 0xFFFFFFFFUL;
    } 
    else return number;
}

void alloc_bmp_header(Image* image) {
    // TODO alokuj image->data_offset bytů pro image->bmp_header
}

int img_load(char* name, Image* image){
    int i;
    unsigned char header[54] = {0};
    unsigned long data_offset;
    unsigned long bits_per_px;
    unsigned long biCompression;

    FILE* f = fopen(name, "rb");

    if (f == NULL) return 1;

    image->data = NULL;
    image->bmp_header = NULL;
    image->format = BMP;

    if (fread(header, sizeof(char), 54, f) != 54 || header[0] != 'B' || header[1] != 'M') {
        fclose(f);
        return 2;
    }

    if ((bits_per_px = bytes_to_long(&header[28], 2)) != 24 ||
        (image->width = bytes_to_long(&header[18], 4)) == 0||
        (image->height = abs_long(bytes_to_long(&header[22],4))) == 0 ||
        (biCompression = bytes_to_long(&header[30], 4)) != 0 ||
        (data_offset = bytes_to_long(&header[10], 4)) < 54) {
        fclose(f);
        return 2;
    }
    image->row_size = ((image->width*3) + 3) / 4 * 4;
    image->data_size = (image->row_size*image->height);

    fseek(f, data_offset, SEEK_SET);

    return 0;
}
