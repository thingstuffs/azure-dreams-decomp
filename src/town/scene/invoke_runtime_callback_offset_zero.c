#include "common.h"
#include "town/scene.h"
#include "town/data.h"

/* Invokes the devkit runtime callback with zero. */

/* Calls overlay_trace_methods - > invoke with 0. */
void invoke_runtime_callback_offset_zero(void) {
    overlay_trace_methods->invoke(0);
}
