#ifndef LZW_H
#define LZW_H
#include "payload.h"



/* void fill_alphabet(Payload* payload); */



int lzw_comp(Payload* payload);
int lzw_decomp(Payload* payload);



#endif 