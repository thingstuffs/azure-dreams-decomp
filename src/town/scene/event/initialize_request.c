#include "common.h"
#include "m2c_compat.h"
#include "town/data.h"

/* Returns the default request data. */
void *initialize_request(void) {
    return &scene_request_default_data;
}
