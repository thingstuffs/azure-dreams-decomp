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

/* Initialize frame data and ordering tables and enable the display. */
void init_frame_buffers_for_scene(void)
{
    u8 *buffer_base;
    s32 flags;

    flags = runtime_dispatch_state.status_flags;
    flags |= 1;
    runtime_dispatch_state.status_flags = flags;
    buffer_base = gpu_scratch_buffer_base;
    gpu_scratch_write_pointer = buffer_base;
    reset_node_pool(buffer_base);
    reset_scene_frame_callback_list();
    g_game_work.draw_buffer = upper_draw_context;
    ClearOTagR(upper_draw_context->orderTag, 0x218);
    ClearOTagR(alternate_frame_ordering_table.ot, 0x218);
    {
        GpuContext *frame_data = g_game_work.draw_buffer;
        frame_data->packetCursor = frame_data->packets;
    }
    SetDispMask(1);
    clear_vram_row_upload_cache();
    set_scene_phase_callback((s32)begin_object_scene_resource_loading);
}
