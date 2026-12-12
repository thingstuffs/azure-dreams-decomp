#include "shared/gpu_packets.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "engine/graphics/frame_context.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "engine/graphics/image_scratch.h"

/* Initializes frame data and ordering tables, then enables display output. */
void init_frame_buffers(void)
{
    u8 *buffer_base;

    runtime_dispatch_state.status_flags |= 1;
    buffer_base = gpu_scratch_buffer_base;
    /* BYTES: sched1/sched2 region barrier or tie: unwrap reorders independent insns (no memory dependence). */
    do {
        gpu_scratch_write_pointer = buffer_base;
    } while (0);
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
    set_scene_phase_callback((s32)begin_scene_dispatch_resource_loading);
}
