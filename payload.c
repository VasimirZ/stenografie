#include <stdio.h>
#include <stdlib.h>
#include "payload.h"

void init_payload(Payload* payload) {
    payload->data = NULL;
    payload->data_size = 0;
    payload->lzwed_data = NULL;
    payload->lzwed_size = 0;
}

int load_payload(const char* name, Payload* payload) {
    FILE* f = fopen(name, "rb");
    long size;

    if (f == NULL) return 1;
    if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return 1;
    }

    /* +1: even an empty file gets a non-NULL buffer (lzw_comp rejects NULL) */
    payload->data = malloc((size_t)size + 1);
    if (payload->data == NULL) {
        fclose(f);
        return 1;
    }
    if (fread(payload->data, 1, (size_t)size, f) != (size_t)size) {
        free(payload->data);
        payload->data = NULL;
        fclose(f);
        return 1;
    }
    fclose(f);
    payload->data_size = (size_t)size;
    return 0;
}

int save_payload(const char* name, const Payload* payload) {
    FILE* f = fopen(name, "wb");

    if (f == NULL) return 1;
    if (payload->data_size > 0 &&
        fwrite(payload->data, 1, payload->data_size, f) != payload->data_size) {
        fclose(f);
        return 1;
    }
    return fclose(f) != 0;
}

void free_payload(Payload* payload) {
    free(payload->data);
    free(payload->lzwed_data);
    payload->data = NULL;
    payload->lzwed_data = NULL;
    payload->data_size = 0;
    payload->lzwed_size = 0;
}

