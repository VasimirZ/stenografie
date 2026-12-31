#ifndef CRC32_H
#define CRC32_H

#include <stddef.h>

/**
 * @brief Spocita CRC-32 (stejny jako v ZIP a PNG).
 * @param data vstupni data
 * @param n delka dat v bytech
 * @return kontrolni soucet
 */
unsigned int crc32_calc(unsigned char* data, size_t n);

#endif