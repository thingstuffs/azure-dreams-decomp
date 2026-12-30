#include "common.h"
#include "engine/scene.h"
#include "slus.h"
#include "engine/graphics/image_scratch.h"

/* Reset the GPU scratch cursor and schedule resource loading for the current dispatch entry. */
void begin_object_scene_resource_loading(void) {
    gpu_scratch_write_pointer = gpu_scratch_buffer_base;
    set_scene_phase_callback(load_object_scene_dispatch_resources);
}
