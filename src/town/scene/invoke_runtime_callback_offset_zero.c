#include "common.h"
#include "town/scene.h"
#include "town/data.h"


/* Calls overlay_trace_methods->invoke with 0; the script that calls this branches on the result. */
s32 invoke_runtime_callback_offset_zero(void) {
    return overlay_trace_methods->invoke(0);
}
