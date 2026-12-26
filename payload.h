#ifndef PAYLOAD_H
#define PAYLOAD_H

#include <stddef.h>

typedef struct {
    unsigned char* data;        /* original (uncompressed) payload */
    size_t data_size;
    unsigned char* lzwed_data;  /* LZW-compressed payload */
    size_t lzwed_size;
} Payload;

void init_payload(Payload* payload);

/* reads the whole file into payload->data; returns 0 ok, 1 error */
int load_payload(const char* name, Payload* payload);

/* writes payload->data into a file; returns 0 ok, 1 error */
int save_payload(const char* name, const Payload* payload);

void free_payload(Payload* payload);

#endif