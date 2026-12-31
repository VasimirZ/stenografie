#ifndef PAYLOAD_H
#define PAYLOAD_H

#include <stddef.h>

/**
 * @brief Uzitecny obsah v puvodni a komprimovane podobe.
 */
typedef struct {
    unsigned char* data;
    size_t data_size;
    unsigned char* lzwed_data;
    size_t lzwed_size;
} Payload;

/**
 * @brief Vynuluje strukturu.
 * @param payload inicializovana struktura
 */
void init_payload(Payload* payload);

/**
 * @brief Nacte cely soubor do payload->data.
 * @param name cesta k souboru
 * @param payload struktura, kam se ulozi data
 * @return 0 pri uspechu, 1 pri chybe
 */
int load_payload(const char* name, Payload* payload);

/**
 * @brief Zapise payload->data do souboru, existujici prepise.
 * @param name cesta k souboru
 * @param payload ukladana data
 * @return 0 pri uspechu, 1 pri chybe
 */
int save_payload(const char* name, const Payload* payload);

/**
 * @brief Uvolni oba buffery a vynuluje delky.
 * @param payload uvolnovana struktura
 */
void free_payload(Payload* payload);

#endif