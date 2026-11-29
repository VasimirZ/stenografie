#include "image.h"
#include <stdio.h>
#include <stdlib.h>
#include <png.h> 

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


int img_load(char* name, Image* image){
    int ret_val;
    unsigned char header[54] = {0};


    FILE* f = fopen(name, "rb");

    if (f == NULL) return 1;

    image->data = NULL;
    image->bmp_header = NULL;


    if(fread(header, sizeof(char), 8, f) != 8) {
        fclose(f);
        return 2;
    }
    if(!png_sig_cmp(header, 0, 8)) {
        rewind(f);
        ret_val = png_load(f, image);
        fclose(f);
        return ret_val;
    }
    rewind(f);

    if ((fread(header, sizeof(char), 54, f) != 54 || 
    (header[0] != 'B' || header[1] != 'M'))) {
        fclose(f);
        return 2;
    } else {
        ret_val = bmp_load(f, image, header);
        fclose(f);
        return ret_val;
    }
}



int bmp_load(FILE* f, Image* image, unsigned char* header){
    unsigned long data_offset;
    unsigned long bits_per_px;
    unsigned long biCompression;

    rewind(f);
    image->format = BMP;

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

    if(!(image->bmp_header = malloc(data_offset)) ||
    !(image->data = malloc(image->data_size))) {
        return 2;
    }
    
    rewind(f);
    fread(image->bmp_header, sizeof(char), 54, f);


    printf("width:       %lu\n", (unsigned long)image->width);
    printf("height:      %lu\n", (unsigned long)image->height);
    printf("format:      %d (0 = PNG, 1 = BMP)\n", (int)image->format);
    printf("row_size:    %lu\n", (unsigned long)image->row_size);
    printf("data_size:   %lu\n", (unsigned long)image->data_size);
    printf("blue_offset: %lu\n", (unsigned long)image->blue_offset);
    printf("header_size: %lu\n", (unsigned long)image->header_size);
    printf("data:        %p\n", (void*)image->data);
    printf("bmp_header:  %p\n", (void*)image->bmp_header);
    return 0;
}

int png_load(FILE* f, Image* image){

    printf("tohle je png\n");
    return 0;
}

void img_free(Image* image) {
    free(image->data);
    free(image->bmp_header);
    image->data = NULL;
    image->bmp_header = NULL;
}

size_t img_capacity(const Image* image) {
    return image->width * image->height;
}

static unsigned char* px_blue(const Image* im, size_t n) {
    size_t row = n / im->width;
    size_t col = n % im->width;
/*     if (im->bottom_up_dir) row = im->height - 1 - row; */
    return im->data + row * im->row_size + col * 3 + im->blue_offset;
}

int img_get_bit(const Image* image, size_t n) {
    return *px_blue(image, n) & 1;
}

int img_set_bit(Image* image, size_t n, int bit) {
    unsigned char* p;
    if (n >= img_capacity(image)) return 1;
    p = px_blue(image, n);
    *p = (unsigned char)((*p & 0xFE) | (bit & 1));
    return 0;
}
