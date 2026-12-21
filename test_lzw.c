#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lzw.h"

int main(void) {
    char input[] = "ABABABA";
    Payload payload;
    size_t i;

    payload.data = (unsigned char *)input;
    payload.lzwed_data = NULL;
    payload.phrases = NULL;
    payload.phrase_lengths = NULL;
    payload.data_size = strlen(input);
    payload.lzwed_size = 0;
    payload.alphabet_size = 0;

    if (lzw_comp(&payload) != 0) {
        fprintf(stderr, "Chyba pri kompresi.\n");
        return 1;
    }

    printf("Vstup:  \"%s\" (%lu bytu)\n", input, (unsigned long)payload.data_size);
    printf("Vystup: %lu bytu (hex):", (unsigned long)payload.lzwed_size);

    for (i = 0; i < payload.lzwed_size; i++) {
        printf(" %02X", (unsigned int)payload.lzwed_data[i]);
    }
    printf("\n");

    free(payload.lzwed_data);
    return 0;
}