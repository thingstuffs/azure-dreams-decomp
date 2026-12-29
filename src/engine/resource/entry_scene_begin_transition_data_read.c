#include "common.h"
#include "engine/effect/resource_transition.h"

#include "engine/graphics.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "engine/text.h"
#include "slus/gpu_scratch_data.h"


/* Once the transition image is ready, loads it, starts the data read and installs report_task_done_and_remove_node. */
void load_transition_image_and_begin_data_read(struct ResourceTransitionBody *record) {
    if (record->image_ready != 0) {
        run_image_load_commands(IMAGE_LOAD_BUFFER, gpu_scratch_write_pointer);
        DrawSync(GPU_SYNC_WAIT);
        scene_begin_transition_data_read(&record->data_ready);
        NODE_HEADER(record)->update_callback = &report_task_done_and_remove_node;
    }
}
