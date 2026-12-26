#ifndef CRC32_H
#define CRC32_H

#include <stddef.h>

/* standard CRC-32 (the same as in ZIP / PNG) */
unsigned int crc32_calc(unsigned char* data, size_t n);

#endif