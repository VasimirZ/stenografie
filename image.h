#ifndef IMAGE
#define IMAGE

#include <stdio.h>

// načte 
int img_load(char* name);

int img_save(char* name, FILE* image);

int img_close(FILE* image);

int capacity(FILE* image);

#endif