#ifndef LZW_H
#define LZW_H
#include "payload.h"


/**
 * @brief Zkomprimuje payload->data do payload->lzwed_data.
 * @param payload data ke kompresi a misto pro vysledek
 * @return 0 pri uspechu, -1 pri chybe
 */
int lzw_comp(Payload* payload);

/**
 * @brief Dekomprimuje payload->lzwed_data do payload->data.
 * @param payload komprimovana data a misto pro vysledek
 * @return 0 pri uspechu, -1 pri poskozenych datech nebo chybe alokace
 */
int lzw_decomp(Payload* payload);


/* void fill_alphabet(Payload* payload); */
#endif 