#include <stdlib.h>
#include <stdio.h>
#include "image.h"
#include "payload.h"
#include "steg.h"

/**
 * @brief Chybovy kod a text hlaseni.
 */
typedef struct {
    Error code;
    const char* message;
} ErrInfo;

/**
 * @brief Tabulka chybovych hlaseni.
 */
static const ErrInfo ErrText[] = {
    {FILE_ERR,       "Error: Cannot open file"},
    {FORMAT_ERR,     "Error: Unsupported image format"},
    {CAPACITY_ERR,   "Error: Image capacity exceeded"},
    {NO_PAYLOAD_ERR, "Error: No payload found"},
    {CORRUPT_ERR,    "Error: Hidden data corrupted"},
    {INTERNAL_ERR,   "Error: Internal error"}
};

/**
 * @brief Vypise na stderr hlaseni k chybovemu kodu.
 * @param code navratovy kod ze steg_hide() nebo steg_extract()
 */
void print_error(int code) {
    size_t i;
    for (i = 0; i < sizeof(ErrText) / sizeof(ErrText[0]); i++) {
        if ((int)ErrText[i].code == code) {
            fprintf(stderr, "%s\n", ErrText[i].message);
            return;
        }
    }
    fprintf(stderr, "Error: Unknown error\n");
}

void print_argman_err() {
    fprintf(stderr, "Arguments manual\nArguments correct form: stegim.exe <image[.png|.bmp]> <-h/-x> <payload>\n");

}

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

    return EXIT_SUCCESS;
}


int main(int argc, char** argv) {
    char* img_name;
    char* direction;
    char* payload;
    int ret_val;

    if (arguments_process(argc, argv, &img_name, &direction, &payload)) {
        fprintf(stderr, "Error: Invalid arguments\n");
        print_argman_err();
        return EXIT_FAILURE;
    }

    if (direction[1] == 'h') ret_val = steg_hide(img_name, payload);
    if (direction[1] == 'x') ret_val = steg_extract(img_name, payload);

    if (ret_val) print_error(ret_val);
    return ret_val;
}