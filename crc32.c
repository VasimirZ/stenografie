#include "crc32.h"


unsigned int crc32_calc(unsigned char *data, size_t n) {
    size_t i; 
    int j;
    unsigned int byte, crc, mask;

    crc = 0xFFFFFFFF;
    for(i = 0; i < n; i++) {
        byte = data[i];
        crc = crc ^ byte;
        for (j = 7; j >= 0; j--) {
            mask = 0UL - (crc & 1UL);
            crc = (crc >> 1) ^ (0xEDB88320 & mask);
        }
    }
    return ~crc;
}
