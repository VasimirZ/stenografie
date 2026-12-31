#ifndef STEG_H
#define STEG_H

/**
 * @brief Zkomprimuje soubor a ukryje ho do obrazku, ktery prepise.
 * @param img_name cesta k obrazku
 * @param payload_name cesta k ukryvanemu souboru
 * @return 0 nebo kod chyby (Error v image.h)
 */
int steg_hide(char* img_name, char* payload_name);

/**
 * @brief Vyjme obsah z obrazku, overi ho, dekomprimuje a ulozi.
 * @param img_name cesta k obrazku
 * @param payload_name cesta k vystupnimu souboru
 * @return 0 nebo kod chyby (Error v image.h)
 */
int steg_extract(char* img_name, char* payload_name);

#endif