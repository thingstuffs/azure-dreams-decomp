#include "common.h"

#include "engine/graphics.h"
#include "engine/message/data.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "slus/data.h"

/* Reinitialize the resource directory and script controller, clear script requests and clear both image regions to
 * black. */
void reset_resources_scripts_and_images(void) {
    initialize_runtime_resource_directory();
    clear_script_controller_requests(&runtime_script_state);
    initialize_script_controller(&runtime_script_state);
    ClearImage(&graphics_clear_rectangle_0, 0, 0, 0);
    ClearImage(&graphics_clear_rectangle_1, 0, 0, 0);
}
