#include "shared/gpu_packets.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "engine/graphics/frame_context.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "engine/graphics/image_scratch.h"

/* Reset scene nodes, frame callbacks, packet storage and ordering tables. Enable the display and schedule object
 * resource loading. */
void reset_scene_and_begin_object_loading(void) {
    GpuContext *frame_data;

    runtime_dispatch_state.status_flags |= SCENE_IS_LOADING;
    gpu_scratch_write_pointer = gpu_scratch_buffer_base;
    reset_node_pool();
    reset_scene_frame_callback_list();
    g_game_work.draw_buffer = upper_draw_context;
    ClearOTagR(upper_draw_context->orderTag, GPU_ORDER_COUNT);
    ClearOTagR(alternate_frame_ordering_table.ot, GPU_ORDER_COUNT);
    frame_data = g_game_work.draw_buffer;
    frame_data->packetCursor = frame_data->packets;
    SetDispMask(1);
    clear_vram_row_upload_cache();
    set_scene_phase_callback(begin_object_scene_resource_loading);
}
