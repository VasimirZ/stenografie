#ifndef IMAGE_H
#define IMAGE_H

#include <stdio.h>

/* ocislovane typy chyb */
typedef enum {_, FILE_ERR, FORMAT_ERR, CAPACITY_ERR, NO_PAYLOAD_ERR, CORRUPT_ERR, INTERNAL_ERR} Error;

/* ukladany format, 0 = PNG, 1 = BMP */
typedef enum {PNG, BMP} Format;

/** Struktura s parametry a daty obrazku */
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

/** @brief Nacte obrazek, format pozna podle obsahu (ne podle pripony).
 *  @param name cesta k souboru
 *  @param image vystupni struktura; po uspechu ji uvolni img_free()
 *  @return 0, FILE_ERR (nelze otevrit) nebo FORMAT_ERR */
int img_load(char* name, Image* image);

/** @brief Zapise obrazek v puvodnim formatu.
 *  @param file soubor otevreny v rezimu "wb"
 *  @param image ukladany obrazek
 *  @return 0 nebo FILE_ERR */
int img_save(FILE* file, Image* image);

/** @brief Uvolni data a hlavicku obrazku.
 *  @param image obrazek */
void img_free(Image* image);

/** @brief Kapacita obrazku.
 *  @param image obrazek
 *  @return pocet pixelu, tj. pocet bitu, ktere lze ukryt */
size_t img_capacity(const Image* image);

/** @brief Precte LSB modre slozky n-teho pixelu.
 *  @param image obrazek
 *  @param n index pixelu, musi byt mensi nez img_capacity() (nekontroluje se)
 *  @return 0 nebo 1 */
int img_get_bit(const Image* image, size_t n);

/** @brief Zapise bit do LSB modre slozky n-teho pixelu.
 *  @param image obrazek
 *  @param n index pixelu
 *  @param bit 0 nebo 1
 *  @return 0, nebo 1 pokud je n mimo obrazek */
int img_set_bit(Image* image, size_t n, int bit);

#endif 