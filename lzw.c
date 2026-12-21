#include <stdio.h>
#include <stdlib.h>
#include "lzw.h"

#define DICT_MAX_SIZE 4096 /* 12bit delka kodu (standard v lzw) */
#define EMPTY_PREFIX -1
#define NOT_FOUND_IN_DICT -1
#define BYTE_VALS_C 256 /* 0 až 255 = 256 hodnot */

typedef struct {
    int prefix;          /* klic prev phrase (-1 pro 1-bytove zakladni znaky) */
    unsigned char byte;  /* last phrase byte */
} DictEntry;

typedef struct {
    DictEntry entries[DICT_MAX_SIZE];
    size_t size;
} Dictionary;

/* Inicializuje slovnik pro všechny hodnoty unsigned bytu */
void dict_init(Dictionary *dict) {
    size_t i;

    for (i = 0; i < BYTE_VALS_C; i++) {
        dict->entries[i].prefix = EMPTY_PREFIX;
        dict->entries[i].byte = (unsigned char)i;
    }
    dict->size = BYTE_VALS_C;
}


/* Hleda frazi (prefix + byte) ve slovniku. Vraci jeji kod nebo NOT_FOUND_IN_DICT. */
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

/* Prida novou frazi (prefix + byte) na konec slovniku.
 * Vraci novy kod, nebo NOT_FOUND_IN_DICT pokud je slovnik plny. */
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

    payload->alphabet = malloc(sizeof(size_t));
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

/* Zabali pole 12bitovych kodu (0..4095) do pole bytu (2 kody -> 3 byty).
 * Alokuje vystupni buffer a ulozi ho do *bytes a delku do *bytes_size.
 * Vraci 0 pri uspechu, -1 pri chybe (neplatny kod nebo chyba alokace). */
int ints_to_bytes_12bit(const int *codes,
                        size_t codes_count,
                        unsigned char **bytes,
                        size_t *bytes_size) {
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
    size_t i = 0, lzwed_ints_size = 0;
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
        dict_add(&dict, phrase_code, c);
    }
    payload->lzwed_data = malloc(lzwed_ints_size*sizeof(int));
    if (payload->lzwed_data != NULL){
        for(i = 0; i < lzwed_ints_size; i++){ 
            payload->lzwed_data[i] = lzw_ints[i];
        }
        payload->lzwed_size = lzwed_ints_size;
    }
    if (ints_to_bytes_12bit(lzw_ints, lzwed_ints_size, &payload->lzwed_data, &payload->lzwed_size ) != 0) {
        return -1;
    }
    free(lzw_ints);
    return 0;
}

/* Rozbali pole bytu (2 kody v 3 bytech) zpet na pole 12bitovych int kodu.
 * Alokuje vystupni pole do *ints a ulozi pocet kodu do *ints_count.
 * Vraci 0 pri uspechu, -1 pri chybe (neplatna delka, spatna vypln, malloc). */
static int bytes_to_ints_12bit(const unsigned char *bytes,
                               size_t bytes_size,
                               int **ints,
                               size_t *ints_count) {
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

/* Rekonstruuje frazi pro dany kod ze slovniku do out_buf ve spravnem poradi.
 * Delku fraze ulozi do *out_len. Vraci 0 pri uspechu, -1 pri chybe. */
static int dict_get_phrase(const Dictionary *dict,
                           int code,
                           unsigned char *out_buf,
                           size_t out_buf_size,
                           size_t *out_len) {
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