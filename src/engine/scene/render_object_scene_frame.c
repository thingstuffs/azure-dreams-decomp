#include "common.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "engine/audio.h"
#include "engine/effect.h"
#include "engine/node.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "engine/texture.h"
#include "sdk/libetc.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "slus/animation_tick_data.h"
#include "engine/graphics/image_scratch.h"
#include "slus/scene_frame_data.h"

/* Draw the current frame, swap draw buffers, and wait for optional vertical synchronization. */
void run_object_scene_frame(void) {
    GpuContext *frame;
    GpuContext *next_buffer;

    PutDispEnv(&g_game_work.draw_buffer->disp);
    PutDrawEnv(&g_game_work.draw_buffer->draw);
    DrawOTag(&g_game_work.draw_buffer->orderTag[GPU_ORDER_COUNT - 1]);
    service_cd_command_queue();
    drain_audio_commands_and_service_channels();
    gpu_scratch_write_pointer = gpu_scratch_buffer_base;
    run_frame_callbacks();
    update_controller_buttons_and_triggers();
    next_buffer = upper_draw_context;
    if (g_game_work.draw_buffer == next_buffer) {
        next_buffer++;
    }
    g_game_work.draw_buffer = next_buffer;
    ClearOTagR(next_buffer->orderTag, GPU_ORDER_COUNT);
    frame = g_game_work.draw_buffer;
    frame->packetCursor = frame->packets;
    tick_screen_fade_slots();
    update_nodes_and_render_frame();
    flush_pending_sprite_uploads();
    DrawSync(GPU_SYNC_WAIT);
    if (!scene_skip_vsync) {
        VSync(animation_tick_scale == ANIMATION_ONE_FIELD ? VSYNC_WAIT_NEXT : VSYNC_WAIT_TWO_FIELDS);
    }
}
