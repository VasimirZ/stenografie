#ifndef IMAGE_H
#define IMAGE_H

#include <stdio.h>

typedef enum {_, FILE_ERR, FORMAT_ERR, CAPACITY_ERR, NO_PAYLOAD_ERR, CORRUPT_ERR, INTERNAL_ERR} Error;

typedef enum {PNG, BMP} Format;

typedef struct {
    unsigned char* data;
    size_t width;
    size_t height;
    Format format;
    size_t row_size;
    size_t data_size;
    size_t blue_offset;
    unsigned char* bmp_header;
    size_t header_size;
} Image;


/*  loads image from file   */
int img_load(char* name, Image* image);

/* saves modified image back to the image file */
int img_save(FILE* file, Image* image);

/* frees allocated memory for cloned image file */
void img_free(Image* image);

/* returns image data capacity */
size_t img_capacity(const Image* image);

int img_get_bit(const Image* image, size_t n);

int img_set_bit(Image* image, size_t n, int bit);

#endif 