#include <stdio.h>
#include <stdlib.h>
#include "lzw.h"

#define DICT_MAX_SIZE 4096 /* 12bit delka kodu (standard v lzw) */
#define EMPTY_PREFIX -1

typedef struct {
    int prefix;          /* klic prev phrase (-1 pro 1-bytove zakladni znaky) */
    unsigned char byte;  /* last phrase byte */
} DictEntry;

typedef struct {
    DictEntry entries[DICT_MAX_SIZE];
    size_t size;
} Dictionary;

static void dict_init(Dictionary *dict) {
    size_t i;

    for (i = 0; i < 256; i++) {
        dict->entries[i].prefix = EMPTY_PREFIX;
        dict->entries[i].byte = (unsigned char)i;
    }
    dict->size = 256;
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


int lzw_comp(Payload* payload) {
    size_t i, j;
    char c;
    size_t phrase_n;

/*     fill_alphabet(payload); */

    for(i = 0; i < payload->data_size; i++){
        c = payload->data[i];
        for(j = 0; j < (payload->alphabet_size + phrase_n); j++){
            if(c == payload->alphabet[j]) {

            }
        }
    }
}

int lzw_decomp(Payload* payload) {
    return 0;
}