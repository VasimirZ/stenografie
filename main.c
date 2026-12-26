#include <stdlib.h>
#include <stdio.h>
#include "image.h"
#include "payload.h"
#include "steg.h"

void print_argman_err() {
    fprintf(stderr, "Arguments manual\nArguments correct form: stegim.exe <image[.png|.bmp]> <-h/-x> <payload>\n");

}
/* void print_argman_detailed() {
    printf("Arguments manual\nArguments correct form: stegim.exe ⟨image[.png|.bmp]⟩ ⟨-h/-x⟩ ⟨payload⟩\n");
    printf("Image: name of the bitmap image file inf PNG or BMP format, 24-bit RGB subformat\n");
    printf("Direction switch -h for hiding data into the image, -x for extraction from the image\n");
    printf("Payload: name of a file either containing the data to be hidden or to be used to store the data extracted\n");
} */

int arguments_process(int argc, char** argv, char** img_name, char** direction, char** payload) {
    int i;
    int dir_pos = 0;
    
    char* local_dir = NULL; /* lokální proměnná, pro kontrolu prvků [i]  */

    if (argc != 4) {
        fprintf(stderr, "Wrong number of arguments\n");
        return EXIT_FAILURE;
    }

    /* hledání dir přepínače */
    for (i = 1; i < 4; i++){
        if(argv[i][0] == '-'){
            /* našel se druhý? */
            if (dir_pos) {
                fprintf(stderr, "Invalid arguments\n");
                return EXIT_FAILURE;
            }
            local_dir = argv[i];
            dir_pos = i;
        }
    }

    /* našel se validní dir přepínač? */
    if (dir_pos == 0 || /* missing */
        (local_dir[1] == '\0' || local_dir[2] != '\0') ||  /* nesprávná délka */
        (local_dir[1] != 'h' && local_dir[1] != 'x')) { /* nesprávný znak */
        fprintf(stderr, "Missing or invalid direction argument\n");
        return EXIT_FAILURE;
    }
    *direction = local_dir;

    if (dir_pos != 1) {
        *img_name = argv[1];
    } else *img_name = argv[2];
    if (dir_pos != 3) {
        *payload = argv[3];
    } else *payload = argv[2];

    printf("args ok\n");
    return EXIT_SUCCESS;
}


int main(int argc, char** argv) {
    char* img_name;
    char* direction;
    char* payload;

    if (arguments_process(argc, argv, &img_name, &direction, &payload)) {
        print_argman_err();
        return EXIT_FAILURE;
    }

    if (direction[1] == 'h') return steg_hide(img_name, payload);
    return steg_extract(img_name, payload);
}