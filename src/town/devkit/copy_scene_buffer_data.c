#include "common.h"
#include "town/devkit.h"

/* Take over the overlay work record of the caller. */
void copy_scene_buffer_data(OvWork *source) {
    devkit_scene_copy_buffer = *source;
}
