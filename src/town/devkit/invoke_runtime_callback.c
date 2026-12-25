#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Calls the host's invoke routine with zero and returns its result. A script calls this and jumps back to the call while
 * the result is zero. The method table is copied in by the image entry from its host-supplied argument. */
s32 invoke_runtime_callback(void) {
    return devkit_runtime_methods->invoke(0);
}
