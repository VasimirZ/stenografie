#include <stdio.h>
#include <stdlib.h>
#include "lzw.h"
#include <string.h>

#define DICT_MAX_SIZE 4096 /* 12bit delka kodu (standard v lzw) */
#define EMPTY_PREFIX -1 /* polozka nema predchudce */
#define NOT_FOUND_IN_DICT -1 /* fraze neni ve slovniku, nebo je plny */
#define BYTE_VALS_C 256 /* 0 až 255 = 256 hodnot */

/**
 * @brief Polozka slovniku: fraze s kodem prefix prodlouzena o byte.
 */
typedef struct {
    int prefix;          /* klic prev phrase (-1 pro 1-bytove zakladni znaky) */
    unsigned char byte;  /* last phrase byte */
} DictEntry;

/**
 * @brief Slovnik LZW, index polozky je jeji kod.
 */
typedef struct {
    DictEntry entries[DICT_MAX_SIZE];
    size_t size;
} Dictionary;

/**
 * @brief Rostouci pole bytu pro vystup dekomprese.
 */
typedef struct {
    unsigned char *data;
    size_t size;
    size_t capacity;
} ByteBuffer;


/**
 * @brief Naplni slovnik 256 jednobytovymi frazemi.
 * @param dict inicializovany slovnik
 */
void dict_init(Dictionary *dict) {
    size_t i;

    for (i = 0; i < BYTE_VALS_C; i++) {
        dict->entries[i].prefix = EMPTY_PREFIX;
        dict->entries[i].byte = (unsigned char)i;
    }
    dict->size = BYTE_VALS_C;
}


/**
 * @brief Vyhleda frazi (prefix + byte).
 * @param dict prohledavany slovnik
 * @param prefix kod predchozi fraze nebo EMPTY_PREFIX
 * @param byte pripojovany byte
 * @return kod fraze nebo NOT_FOUND_IN_DICT
 */
int dict_find(const Dictionary *dict, int prefix, unsigned char byte) {
    size_t i;

    if (prefix == EMPTY_PREFIX) {
        return (int)byte;
    }

    for (i = BYTE_VALS_C; i < dict->size; i++) {
        if (dict->entries[i].prefix == prefix && dict->entries[i].byte == byte) {
            return (int)i;
        }
    }

    return NOT_FOUND_IN_DICT;
}

/**
 * @brief Prida frazi (prefix + byte) na konec slovniku.
 * @param dict doplnovany slovnik
 * @param prefix kod predchozi fraze
 * @param byte pripojovany byte
 * @return novy kod, nebo NOT_FOUND_IN_DICT pri plnem slovniku
 */
int dict_add(Dictionary *dict, int prefix, unsigned char byte) {
    int code;

    if (dict->size >= DICT_MAX_SIZE) {
        return NOT_FOUND_IN_DICT;
    }

    code = (int)dict->size;
    dict->entries[dict->size].prefix = prefix;
    dict->entries[dict->size].byte = byte;
    dict->size++;

    return code;
}



/* void fill_alphabet(Payload* payload) {
    size_t i, j, n = 0;
    int found = -1;

    payload->alphabet = malloc(xxx);
    if(!payload->alphabet) return;

    for(i = 0; i < payload->data_size; i++){
        for(j = n-1; j >= 0; j--) {
            if(payload->data[i] == payload->alphabet[j]){
                found = 0;
                break;
            }
        }
        if(found) {
            continue;
        }
        else {
            payload->alphabet[n] = payload->data[i];
            n++;
        }
    }
}
 */

/**
 * @brief Zabali 12bitove kody do bytu (2 kody do 3 bytu).
 * @param codes pole kodu (0 az 4095)
 * @param codes_count pocet kodu
 * @param bytes vystup: alokovane pole bytu (uvolni volajici)
 * @param bytes_size vystup: delka pole bytes
 * @return 0 pri uspechu, -1 pri chybe
 */
int ints_to_bytes_12bit(const int *codes, size_t codes_count, unsigned char **bytes, size_t *bytes_size) {
    size_t size;
    size_t i = 0;
    size_t out_pos = 0;
    unsigned char *out;
    unsigned int c0;
    unsigned int c1;

    if (bytes == NULL || bytes_size == NULL) {
        return -1;
    }

    if (codes_count == 0) {
        *bytes = NULL;
        *bytes_size = 0;
        return 0;
    }

    if (codes == NULL) {
        return -1;
    }

    /* Kazda dvojice kodu zabere 3 byty, pripadny lichy posledni kod 2 byty */
    size = (codes_count / 2) * 3 + (codes_count % 2) * 2;
    out = malloc(size);
    if (out == NULL) {
        return -1;
    }

    /* Zabaleni celych dvojic (2 kody -> 3 byty) */
    while (i + 1 < codes_count) {
        if (codes[i] < 0 || codes[i] >= DICT_MAX_SIZE ||
            codes[i + 1] < 0 || codes[i + 1] >= DICT_MAX_SIZE) {
            free(out);
            return -1;
        }

        c0 = (unsigned int)codes[i];
        c1 = (unsigned int)codes[i + 1];

        out[out_pos]     = (unsigned char)(c0 >> 4);
        out[out_pos + 1] = (unsigned char)(((c0 & 0x0FU) << 4) | (c1 >> 8));
        out[out_pos + 2] = (unsigned char)(c1 & 0xFFU);

        out_pos += 3;
        i += 2;
    }

    /* Pripadny posledni lichy kod (1 kod -> 2 byty, spodni 4 bity nulove) */
    if (i < codes_count) {
        if (codes[i] < 0 || codes[i] >= DICT_MAX_SIZE) {
            free(out);
            return -1;
        }

        c0 = (unsigned int)codes[i];

        out[out_pos]     = (unsigned char)(c0 >> 4);
        out[out_pos + 1] = (unsigned char)((c0 & 0x0FU) << 4);
    }

    *bytes = out;
    *bytes_size = size;
    return 0;
}


int lzw_comp(Payload* payload) {
    size_t i = 0, lzwed_ints_size = 0, changed_c = 0;
    unsigned char c;
    int next, phrase_code = EMPTY_PREFIX;
    Dictionary dict;
    int *lzw_ints;

    if (payload == NULL ||
    payload->data == NULL) {
        return -1;
    }
    if (payload->data_size == 0) {
        payload->lzwed_data = NULL;
        payload->lzwed_size = 0;
        return 0;
    }
    if ((lzw_ints = malloc(sizeof(int)*payload->data_size)) == NULL) return -1;

    dict_init(&dict);

    while(i < payload->data_size){
        phrase_code = EMPTY_PREFIX;
        while(i < payload->data_size){
            c = (unsigned char)payload->data[i];
            changed_c = 1;
            next = dict_find(&dict, phrase_code, c);

            if (next == NOT_FOUND_IN_DICT) {
                break;
            }
            else {
                phrase_code = next;
                i++;
                continue;
            }
        }

        lzw_ints[lzwed_ints_size] = phrase_code;
        lzwed_ints_size++;
        if(changed_c == 1) dict_add(&dict, phrase_code, c);
    }

    if (ints_to_bytes_12bit(lzw_ints, lzwed_ints_size, &payload->lzwed_data, &payload->lzwed_size ) != 0) {
        free(lzw_ints);
        return -1;
    }
    free(lzw_ints);
    return 0;
}

/**
 * @brief Rozbali byty zpet na 12bitove kody.
 * @param bytes zabalena data
 * @param bytes_size delka dat v bytech
 * @param ints vystup: alokovane pole kodu (uvolni volajici)
 * @param ints_count vystup: pocet kodu
 * @return 0 pri uspechu, -1 pri chybe
 */
static int bytes_to_ints_12bit(const unsigned char *bytes, size_t bytes_size, int **ints, size_t *ints_count) {
    size_t count;
    size_t in_pos = 0;
    size_t out_pos = 0;
    int *out;
    unsigned int b0;
    unsigned int b1;
    unsigned int b2;

    if (ints == NULL || ints_count == NULL) {
        return -1;
    }

    if (bytes_size == 0) {
        *ints = NULL;
        *ints_count = 0;
        return 0;
    }

    if (bytes == NULL || bytes_size % 3 == 1) {
        return -1;
    }

    count = (bytes_size / 3) * 2 + (bytes_size % 3 == 2 ? 1 : 0);
    out = malloc(count * sizeof(*out));
    if (out == NULL) {
        return -1;
    }

    /* Rozbaleni celych trojic bytu (3 byty -> 2 kody) */
    while (in_pos + 2 < bytes_size) {
        b0 = (unsigned int)bytes[in_pos];
        b1 = (unsigned int)bytes[in_pos + 1];
        b2 = (unsigned int)bytes[in_pos + 2];

        out[out_pos]     = (int)((b0 << 4) | (b1 >> 4));
        out[out_pos + 1] = (int)(((b1 & 0x0FU) << 8) | b2);

        in_pos += 3;
        out_pos += 2;
    }

    /* Pripadny posledni lichy kod (2 byty -> 1 kod) */
    if (in_pos < bytes_size) {
        b0 = (unsigned int)bytes[in_pos];
        b1 = (unsigned int)bytes[in_pos + 1];

        if ((b1 & 0x0FU) != 0U) {
            free(out);
            return -1;
        }

        out[out_pos] = (int)((b0 << 4) | (b1 >> 4));
    }

    *ints = out;
    *ints_count = count;
    return 0;
}

/**
 * @brief Sestavi frazi patrici k danemu kodu.
 * @param dict slovnik
 * @param code kod fraze
 * @param out_buf buffer pro frazi
 * @param out_buf_size velikost out_buf
 * @param out_len vystup: delka fraze
 * @return 0 pri uspechu, -1 pri chybe
 */
static int dict_get_phrase(const Dictionary *dict, int code, unsigned char *out_buf, size_t out_buf_size, size_t *out_len) {
    size_t len = 0;
    size_t left;
    size_t right;
    unsigned char tmp;

    if (dict == NULL || out_buf == NULL || out_len == NULL) {
        return -1;
    }

    if (code < 0 || (size_t)code >= dict->size) {
        return -1;
    }

    /* 1. Zpetny pruchod od konce fraze k prvnimu bytu (vysledek je pozpatku) */
    while (code != EMPTY_PREFIX) {
        if (code < 0 || (size_t)code >= dict->size || len >= out_buf_size) {
            return -1;
        }

        out_buf[len] = dict->entries[code].byte;
        len++;
        code = dict->entries[code].prefix;
    }

    /* 2. Otoceni pole na miste do spravneho poradi */
    left = 0;
    right = len - 1;
    while (left < right) {
        tmp = out_buf[left];
        out_buf[left] = out_buf[right];
        out_buf[right] = tmp;
        left++;
        right--;
    }

    *out_len = len;
    return 0;
}


/**
 * @brief Pripoji byty na konec bufferu, podle potreby ho zvetsi.
 * @param buffer cilovy buffer
 * @param src pripojovana data
 * @param len pocet bytu
 * @return 0 pri uspechu, -1 pri chybe
 */
static int buffer_append(ByteBuffer *buffer, const unsigned char *src, size_t len) {
    size_t needed;
    size_t new_cap;
    unsigned char *resized;

    if (buffer == NULL) {
        return -1;
    }

    if (len == 0) {
        return 0;
    }

    if (src == NULL) {
        return -1;
    }

    /* Ochrana proti preteceni pri scitani size + len */
    if (len > ((size_t)-1) - buffer->size) {
        return -1;
    }

    needed = buffer->size + len;

    if (needed > buffer->capacity) {
        new_cap = (buffer->capacity == 0) ? 256 : buffer->capacity;
        while (new_cap < needed) {
            if (new_cap > ((size_t)-1) / 2) {
                new_cap = needed;
                break;
            }
            new_cap *= 2;
        }

        resized = realloc(buffer->data, new_cap);
        if (resized == NULL) {
            return -1;
        }

        buffer->data = resized;
        buffer->capacity = new_cap;
    }

    memcpy(buffer->data + buffer->size, src, len);
    buffer->size += len;
    return 0;
}

int lzw_decomp(Payload* payload) {
    int *codes = NULL;
    size_t codes_count = 0;
    size_t i;
    int prev_code;
    int curr_code;
    unsigned char phrase_buffer[DICT_MAX_SIZE];
    size_t phrase_len;
    unsigned char first_byte;
    unsigned char *resized;
    Dictionary dict;
    ByteBuffer out_buffer;

    out_buffer.data = NULL;
    out_buffer.size = 0;
    out_buffer.capacity = 0;

    if (payload == NULL) {
        return -1;
    }

    if (payload->lzwed_size == 0) {
        payload->data = NULL;
        payload->data_size = 0;
        return 0;
    }

    if (payload->lzwed_data == NULL) {
        return -1;
    }

    /* 1. Rozbaleni zabalenych bytu zpet na 12bitove kody */
    if (bytes_to_ints_12bit(payload->lzwed_data, payload->lzwed_size, &codes, &codes_count) != 0) {
        return -1;
    }

    dict_init(&dict);

    /* 2. Prvni kod musi byt jiz v zakladnim slovniku (0..255) */
    prev_code = codes[0];
    if (dict_get_phrase(&dict, prev_code, phrase_buffer, sizeof(phrase_buffer), &phrase_len) != 0 ||
    buffer_append(&out_buffer, phrase_buffer, phrase_len) != 0) {
        free(codes);
        free(out_buffer.data);
        return -1;
    }

    /* 3. Zpracovani ostatnich kodu a postupne doplnovani slovniku */
    for (i = 1; i < codes_count; i++) {
        curr_code = codes[i];

        if (curr_code >= 0 && (size_t)curr_code < dict.size) {
            /* Bezny pripad: kod uz ve slovniku je */
            if (dict_get_phrase(&dict, curr_code, phrase_buffer, sizeof(phrase_buffer), &phrase_len) != 0) {
                free(codes);
                free(out_buffer.data);
                return -1;
            }
            first_byte = phrase_buffer[0];
        } else if (curr_code >= 0 && (size_t)curr_code == dict.size && dict.size < DICT_MAX_SIZE) {
            /* Specialni pripad KwKwK: fraze = predchozi fraze + jeji prvni byte */
            if (dict_get_phrase(&dict, prev_code, phrase_buffer, sizeof(phrase_buffer), &phrase_len) != 0 ||
            phrase_len >= sizeof(phrase_buffer)) {
                free(codes);
                free(out_buffer.data);
                return -1;
            }
            
            first_byte = phrase_buffer[0];
            phrase_buffer[phrase_len] = first_byte;
            phrase_len++;
        } else {
            /* Neplatny nebo poskozeny vstupni kod */
            free(codes);
            free(out_buffer.data);
            return -1;
        }

        if (buffer_append(&out_buffer, phrase_buffer, phrase_len) != 0) {
            free(codes);
            free(out_buffer.data);
            return -1;
        }

        /* Doplnime slovnik stejne jako komprese v predchozim kroku */
        dict_add(&dict, prev_code, first_byte);
        prev_code = curr_code;
    }

    free(codes);

    /* Zmenseni vysledneho bufferu na presnou delku dekomprimovanych dat */
    if (out_buffer.size > 0 && out_buffer.size < out_buffer.capacity) {
        resized = realloc(out_buffer.data, out_buffer.size);
        if (resized != NULL) {
            out_buffer.data = resized;
        }
    }

    payload->data = out_buffer.data;
    payload->data_size = out_buffer.size;
    return 0;
    
}