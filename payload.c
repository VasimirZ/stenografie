#include <stdlib.h>
#include "payload.h"


void free_payload(Payload* payload){
    free(payload->data);
    free(payload->alphabet);
    payload->data = NULL;
    payload->alphabet = NULL;
}