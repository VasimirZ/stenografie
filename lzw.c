#include <stdio.h>
#include <stdlib.h>
#include "lzw.h"


void fill_alphabet(Payload* payload) {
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



int lzw(Payload* payload) {
    size_t i, j;
    char c;
    size_t phrase_n;

    fill_alphabet(payload);

    for(i = 0; i < payload->data_size; i++){
        c = payload->data[i];
        for(j = 0; j < (payload->alphabet_size + phrase_n); j++){
            if(c == payload->alphabet[j]) {

            }
        }
    }
}