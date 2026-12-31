#include "image.h"
#include <stdio.h>
#include <stdlib.h>
#include <png.h> 

/** @brief Slozi cislo z az 4 bytu ulozenych v poradi little-endian. 
 *  @param bytes zdrojove byty
 *  @param size pocet bytu (nejvyse 4)
 *  @return slozene cislo */
unsigned long bytes_to_long(const unsigned char* bytes, int size){
    int i;
    unsigned long number = 0;
    for (i = size - 1; i >= 0; i--) {
        number = number << 8;
        number = number + (unsigned long)bytes[i];
    }
    return number;
}

/** @brief Absolutni hodnota 32bitoveho cisla ve dvojkovem doplnku.
 *  @param number nactena 32bitova hodnota
 *  @return absolutni hodnota */
unsigned long abs_long(unsigned long number) {
    if (number >= 0x80000000UL) { 
        return (~number + 1) & 0xFFFFFFFFUL;
    } 
    else return number;
}

void img_free(Image* image) {
    free(image->data);
    free(image->bmp_header);
    image->data = NULL;
    image->bmp_header = NULL;
}

/** @brief Zapise puvodni hlavicku BMP a pixely.
 *  @param f soubor, kam se zapise
 *  @param image struktura obsahujici hlavicku a pixely
 *  @return 0 nebo FILE_ERR */
int bmp_save(FILE* f, Image* image) {
    if (fwrite(image->bmp_header, 1, image->header_size, f) != image->header_size) {
        return FILE_ERR;
    }
    if (fwrite(image->data, 1, image->data_size, f) != image->data_size) {
        return FILE_ERR;
    }
    return 0;
}

/** @brief Zapise pixely jako 8bitove RGB PNG pomoci libpng.
 *  @param f soubor, kam se zapise
 *  @param image struktura obsahujici hlavicku a pixely
 *  @return 0 nebo FILE_ERR */
int png_save(FILE* f, Image* image) {
    png_structp png = NULL;
    png_infop info = NULL;
    size_t y;

    png = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png) return FILE_ERR;

    info = png_create_info_struct(png);
    if (!info) {
        png_destroy_write_struct(&png, NULL);
        return FILE_ERR;
    }

    if (setjmp(png_jmpbuf(png))) {
        png_destroy_write_struct(&png, &info);
        return FILE_ERR;
    }

    png_init_io(png, f);

    png_set_IHDR(png, info, (png_uint_32)image->width, (png_uint_32)image->height, 8, 
    PNG_COLOR_TYPE_RGB, PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);

    png_write_info(png, info);

    for (y = 0; y < image->height; y++) {
        png_write_row(png, image->data + y * image->row_size);
    }

    png_write_end(png, NULL);
    png_destroy_write_struct(&png, &info);

    return 0;
}

int img_save(FILE* f, Image* image) {
    int ret_val = -1;
    if(image->format == BMP) {
        ret_val = bmp_save(f,image);
    }
    if(image->format == PNG) {
        ret_val = png_save(f,image);
    }
    return ret_val;
}

/**
 * @brief Zkontroluje hlavicku BMP (24 bitu, bez komprese) a nacte data.
 * @param f cteny obrazek
 * @param image struktura, kam se ulozi data
 * @param header prvnich 54 bytu souboru
 * @return 0 nebo FORMAT_ERR 
 */
int bmp_load(FILE* f, Image* image, unsigned char* header){
    unsigned long data_offset;

    rewind(f);
    image->format = BMP;
    image->blue_offset = 0;

    /* kontrola formatu z hlavicky */
    if ((bytes_to_long(&header[28], 2)) != 24 ||
        (image->width = bytes_to_long(&header[18], 4)) == 0||
        (image->height = abs_long(bytes_to_long(&header[22],4))) == 0 ||
        (bytes_to_long(&header[30], 4)) != 0 ||
        (data_offset = bytes_to_long(&header[10], 4)) < 54) {
        img_free(image);
        return FORMAT_ERR;
    }
    /* radek BMP je zarovnan na nasobek 4 bytu */
    image->row_size = ((image->width*3) + 3) / 4 * 4; 
    image->data_size = (image->row_size*image->height);
    image->header_size = data_offset;    


    if(!(image->bmp_header = malloc(data_offset)) ||
    !(image->data = malloc(image->data_size))) {
        img_free(image);
        return INTERNAL_ERR;
    }
    
    rewind(f);
    if(fread(image->bmp_header, sizeof(char), data_offset, f) != data_offset ||
    fread(image->data, sizeof(char), image->data_size, f) != image->data_size)  {
        img_free(image);
        return FORMAT_ERR;
    }
    return 0;
}

/**
 * @brief Nacte PNG, prijima jen 24-bit RGB.
 * @param f cteny obrazek, nastaveny na zacatek
 * @param image struktura, kam se ulozi data
 * @return 0 nebo FORMAT_ERR
 */
int png_load(FILE* f, Image* image){
    png_structp png = NULL;
    png_infop info = NULL;
    png_bytep* row_pointers = NULL;
    size_t y;

    png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png) return FORMAT_ERR;

    info = png_create_info_struct(png);
    if (!info) {
        png_destroy_read_struct(&png, NULL, NULL);
        return FORMAT_ERR;
    }

    if (setjmp(png_jmpbuf(png))) {
        free(row_pointers);
        img_free(image);
        png_destroy_read_struct(&png, &info, NULL);
        return FORMAT_ERR;
    }
    png_init_io(png, f);
    png_read_info(png, info);

    if (png_get_color_type(png, info) != PNG_COLOR_TYPE_RGB || 
    png_get_bit_depth(png, info) != 8) {
        png_destroy_read_struct(&png, &info, NULL);
        return FORMAT_ERR;
    }
    png_read_update_info(png, info);
    image->format      = PNG;
    image->width       = png_get_image_width(png, info);
    image->height      = png_get_image_height(png, info);
    image->row_size    = png_get_rowbytes(png, info); /* odpovídá width * 3 */
    image->data_size   = image->row_size * image->height;
    image->blue_offset = 2;
    image->header_size = 0;

    if (!(image->data = malloc(image->data_size)) || 
    !(row_pointers = malloc(image->height * sizeof(png_bytep)))) {
        free(row_pointers);
        img_free(image);
        png_destroy_read_struct(&png, &info, NULL);
        return INTERNAL_ERR;
    }

    for (y = 0; y < image->height; y++) {
        row_pointers[y] = image->data + y * image->row_size;
    }
    png_read_image(png, row_pointers);
    png_read_end(png, NULL);

    free(row_pointers);
    png_destroy_read_struct(&png, &info, NULL);
    return 0;
}

int img_load(char* name, Image* image){
    int ret_val;
    unsigned char header[54] = {0};


    FILE* f = fopen(name, "rb");

    if (f == NULL) return FILE_ERR;

    image->data = NULL;
    image->bmp_header = NULL;


    if(fread(header, sizeof(char), 8, f) != 8) {
        fclose(f);
        return FORMAT_ERR;
    }
    /* png_sig_cmp vraci 0 pokud sig souhlasi */
    if(!png_sig_cmp(header, 0, 8)) { 
        rewind(f);
        ret_val = png_load(f, image);
        fclose(f);
        return ret_val;
    }
    rewind(f);

    if ((fread(header, sizeof(char), 54, f) != 54 || 
    (header[0] != 'B' || header[1] != 'M') ||
    (bytes_to_long(&header[28], 2) != 24) ||
    (bytes_to_long(&header[30], 4) != 0))) {
        fclose(f);
        return FORMAT_ERR;
    } else {
        ret_val = bmp_load(f, image, header);
        fclose(f);
        return ret_val;
    }
}

size_t img_capacity(const Image* image) {
    return image->width * image->height;
}

/**
 * @brief Najde modrou slozku n-teho pixelu.
 * @param im nacteny obrazek
 * @param n index pixelu
 * @return ukazatel do im->data
 */
unsigned char* px_blue(const Image* image, size_t n) {
    size_t row = n / image->width;
    size_t col = n % image->width;
    return image->data + row * image->row_size + col * 3 + image->blue_offset;
}

int img_get_bit(const Image* image, size_t n) {
    return *px_blue(image, n) & 1;
}

int img_set_bit(Image* image, size_t n, int bit) {
    unsigned char* p;
    if (n >= img_capacity(image)) return 1;
    p = px_blue(image, n);
    /* lsb vynuluje a nastavi na bit */
    *p = (unsigned char)((*p & 0xFE) | (bit & 1)); 
    return 0;
}


