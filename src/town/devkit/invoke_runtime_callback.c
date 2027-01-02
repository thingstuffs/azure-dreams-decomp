#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Asks the host to open the storage window (script call 24, option 0) and returns its result. A script calls this and
 * jumps back to the call while the result is zero. The method table is copied in by the image entry from its
 * host-supplied argument. */
ObjectNodeHeader *invoke_runtime_callback(void) {
    return devkit_runtime_methods->open_twin_souko(0);
}
