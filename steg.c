#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "steg.h"
#include "image.h"
#include "payload.h"
#include "lzw.h"
#include "crc32.h"

/* delka hlavicky */
#define HDR_SIZE 16   /* signatura (8) + compressed length (4) + crc32 (4) */

/** signatura, podle niz se pozna ulozeny obsah */
const unsigned char MAGIC[8] = {'A', 'N', 'S', 'W', 'I', 'S', '4', '2'};

/**
 * @brief Zapise 32bitove cislo jako 4 byty, nejvyssi prvni.
 * @param p cil o velikosti 4 byty
 * @param v zapisovana hodnota
 */
void put_u32(unsigned char* p, unsigned long v) {
    p[0] = (unsigned char)(v >> 24);
    p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8);
    p[3] = (unsigned char)v;
}

/**
 * @brief Precte 32bitove cislo ulozene funkci put_u32().
 * @param p zdroj o velikosti 4 byty
 * @return prectena hodnota
 */
unsigned long get_u32(const unsigned char* p) {
    return ((unsigned long)p[0] << 24) | 
    ((unsigned long)p[1] << 16) |
    ((unsigned long)p[2] << 8)  |  
    (unsigned long)p[3];
}

/**
 * @brief Sestavi blok k ukryti: signatura, delka, CRC32, komprimovana data
 * @param p zkomprimovany payload
 * @param data_size vystup: delka bloku
 * @return alokovany blok (uvolni volajici) nebo NULL
 */
unsigned char* prep_data_to_hide(const Payload* p, size_t* data_size) {
    unsigned char* data = malloc(HDR_SIZE + p->lzwed_size);

    if (data == NULL) return NULL;
    memcpy(data, MAGIC, 8);
    put_u32(data + 8, (unsigned long)p->lzwed_size);
    put_u32(data + 12, crc32_calc(p->lzwed_data, p->lzwed_size));
    if (p->lzwed_size > 0) memcpy(data + HDR_SIZE, p->lzwed_data, p->lzwed_size);
    *data_size = HDR_SIZE + p->lzwed_size;
    return data;
}

/**
 * @brief Zapise byty do pixelu od zacatku obrazku, kazdy od nejvyssiho bitu.
 * @param img upravovany obrazek
 * @param src zdrojova data
 * @param n pocet bytu
 */
void write_bytes(Image* img, const unsigned char* src, size_t n) {
    size_t i;
    for (i = 0; i < n * 8; i++)
        img_set_bit(img, i, (src[i / 8] >> (7 - i % 8)) & 1);
}

/**
 * @brief Precte byty z LSB pixelu.
 * @param img cteny obrazek
 * @param first_bit index prvniho pixelu
 * @param dst cil, musi byt predem vynulovany
 * @param n pocet bytu
 */
void read_bytes(const Image* img, size_t first_bit, unsigned char* dst, size_t n) {
    size_t i;
    for (i = 0; i < n * 8; i++)
        dst[i / 8] |= (unsigned char)(img_get_bit(img, first_bit + i) << (7 - i % 8));
}

int steg_hide(char* img_name, char* payload_name) {
    Image img;
    Payload pl;
    unsigned char* block = NULL;
    size_t block_size = 0;
    FILE* f;
    int ret_val = 0;

    init_payload(&pl);
    ret_val = img_load(img_name, &img);
    if (ret_val) return ret_val;

    if (load_payload(payload_name, &pl)) { 
        ret_val = FILE_ERR;
        free(block);
        free_payload(&pl);
        img_free(&img);
        return ret_val; 
    }

    if (lzw_comp(&pl) ||
    (block = prep_data_to_hide(&pl, &block_size)) == NULL) { 
        ret_val = INTERNAL_ERR;     
        free(block);
        free_payload(&pl);
        img_free(&img);
        return ret_val;
    }

    /* one bit per pixel; checked before anything in the image is changed */
    if (img_capacity(&img) / 8 < block_size) { 
        ret_val = CAPACITY_ERR;
        free(block);
        free_payload(&pl);
        img_free(&img);
        return ret_val; 
    }

    write_bytes(&img, block, block_size);

    f = fopen(img_name, "wb");
    if (f == NULL) { 
        ret_val = FILE_ERR;
        free(block);
        free_payload(&pl);
        img_free(&img);
        return ret_val; 
    }
    ret_val = img_save(f, &img);
    if (fclose(f) != 0 && ret_val == 0) ret_val = FILE_ERR;
    else ret_val = 0;
    free(block);
    free_payload(&pl);
    img_free(&img);
    return ret_val;
}


int steg_extract(char* img_name, char* payload_name) {
    Image img;
    Payload pl;
    unsigned char hdr[HDR_SIZE];
    size_t cap, comp_len;
    unsigned long crc;
    int ret_val = 0;

    init_payload(&pl);
    ret_val = img_load(img_name, &img);
    if (ret_val) return ret_val;

    cap = img_capacity(&img) / 8;                       /* capacity in bytes */
    if (cap < HDR_SIZE) {
        ret_val = NO_PAYLOAD_ERR;
        free_payload(&pl);
        img_free(&img);
        return ret_val;
    }

    memset(hdr, 0, HDR_SIZE);
    read_bytes(&img, 0, hdr, HDR_SIZE);
    if (memcmp(hdr, MAGIC, 8) != 0) {
        ret_val = NO_PAYLOAD_ERR;
        free_payload(&pl);
        img_free(&img);
        return ret_val;
    }

    comp_len = (size_t)get_u32(hdr + 8);
    crc = get_u32(hdr + 12);
    /* cap - HDR_SIZE aby nepretekl */
    if (comp_len > cap - HDR_SIZE) {
        ret_val = CORRUPT_ERR;
        free_payload(&pl);
        img_free(&img);
        return ret_val;
    }

    pl.lzwed_data = calloc(comp_len + 1, 1);
    if (pl.lzwed_data == NULL) {
        ret_val = INTERNAL_ERR;
        free_payload(&pl);
        img_free(&img);
        return ret_val;
    }
    pl.lzwed_size = comp_len;
    read_bytes(&img, 8 * HDR_SIZE, pl.lzwed_data, comp_len);

    if (crc32_calc(pl.lzwed_data, comp_len) != crc || lzw_decomp(&pl)) {
        ret_val = CORRUPT_ERR;
        free_payload(&pl);
        img_free(&img);
        return ret_val;
    }

    if (save_payload(payload_name, &pl)) ret_val = FILE_ERR;
    else ret_val = 0;

    free_payload(&pl);
    img_free(&img);
    return ret_val;
}