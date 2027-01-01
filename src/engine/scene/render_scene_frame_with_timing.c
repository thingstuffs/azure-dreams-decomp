#include "shared/gpu_packets.h"
#include "shared/game_state.h"
#include "common.h"
#include "shared/game_work.h"

#include "engine/audio.h"
#include "engine/effect.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "engine/texture.h"
#include "sdk/libetc.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "slus/scene_frame_data.h"
#include "engine/graphics/image_scratch.h"
#include "slus/animation_tick_data.h"
#include "sdk/libapi.h"
#include "dungeon/player.h"
#include "shared/action_log_codes.h"

/* Present the frame, switch draw buffers, and synchronize frame timing. */
void run_scene_frame_with_timing(void) {
    u8 *buffer_base;
    GpuContext *next_buffer;
    void *ordering_table;
    s32 frame_ticks;
    u16 log_flags;

    PutDispEnv(&g_game_work.draw_buffer->disp);
    PutDrawEnv(&g_game_work.draw_buffer->draw);
    if (!(GAME_STATE->log.head.flags & LOG_RESTORE)) {
        DrawOTag(&g_game_work.draw_buffer->orderTag[GPU_ORDER_COUNT - 1]);
    }
    service_cd_command_queue();
    drain_audio_commands_and_service_channels();
    buffer_base = gpu_scratch_buffer_base;
    gpu_scratch_write_pointer = buffer_base;
    run_frame_callbacks();
    update_controller_buttons_and_triggers();

    next_buffer = upper_draw_context;
    if (g_game_work.draw_buffer == next_buffer) {
        next_buffer++;
    }
    ordering_table = next_buffer->orderTag;
    g_game_work.draw_buffer = next_buffer;
    ClearOTagR(ordering_table, GPU_ORDER_COUNT);
    g_game_work.draw_buffer->packetCursor = g_game_work.draw_buffer->packets;
    tick_screen_fade_slots();
    update_active_nodes_and_render_frame();
    if (!(GAME_STATE->log.head.flags & LOG_RESTORE)) {
        DrawSync(GPU_SYNC_WAIT);
    }
    flush_pending_sprite_uploads();
    DrawSync(GPU_SYNC_WAIT);
    frame_ticks = GetRCnt(1) + 255;
    log_flags = GAME_STATE->log.head.flags;
    frame_ticks >>= 8;
    last_frame_ticks = frame_ticks;
    if (!(log_flags & LOG_RESTORE)) {
        if (scene_skip_vsync == 0) {
            VSync((animation_tick_scale != ANIMATION_ONE_FIELD) * VSYNC_WAIT_TWO_FIELDS);
        }
    }
    ResetRCnt(1);
}
