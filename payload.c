#include <stdlib.h>
#include "payload.h"


void free_payload(Payload* payload){
    free(payload->data);
    free(payload->lzwed_data);
    payload->data = NULL;
    payload->lzwed_data = NULL;
}