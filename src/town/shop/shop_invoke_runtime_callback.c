#include "common.h"
#include "town/shop.h"
#include "town/data.h"

/* Calls the host's invoke routine with zero. The method table is copied in by the devkit image entry from its
 * host-supplied argument; no disc code stores this slot and nothing on the disc calls this function. */
void invoke_runtime_callback(void) {
    devkit_runtime_methods->invoke(0);
}
