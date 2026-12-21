#ifndef PAYLOAD_H
#define PAYLOAD_H

typedef struct {
    unsigned char* data;
    unsigned char* lzwed_data;
    size_t lzwed_size;
    char* phrases;
    size_t* phrase_lengths;
    size_t data_size;
    size_t alphabet_size;
} Payload;

int load_payload(Payload* payload);


void free_payload(Payload* payload);

#endif 