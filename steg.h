#ifndef STEG_H
#define STEG_H

/* both return the program exit code (0 = ok, see ErrCode in image.h) */

/* compress the payload file and hide it into the image (image file is overwritten) */
int steg_hide(char* img_name, char* payload_name);

/* extract, check and decompress the payload from the image into the payload file */
int steg_extract(char* img_name, char* payload_name);

#endif