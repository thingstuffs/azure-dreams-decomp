#include "common.h"
#include "shared/game_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_floor.h"
#include "shared/runtime_dispatch.h"
#include "shared/object_flags.h"
#include "engine/audio.h"
#include "engine/entity.h"
#include "engine/input.h"
#include "engine/scene.h"
#include "sdk/libc.h"
#include "sdk/libcd.h"
#include "sdk/libetc.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "slus/data.h"
#include "slus/saved_volume_scales_data.h"
#include "slus/runtime_saved_state_data.h"
#include "slus.h"
#include "sdk/libapi.h"

/* Initialize memory card services and disable automatic pad interrupt clearing. */
void initialize_memory_card_services(s32 enable_pad) {
    InitCARD(enable_pad);
    StartCARD();
    _bu_init();
    ChangeClearPAD(0);
}

/*
 * Initialize video, CD, pads, graphics, configuration defaults, and the frame draw buffer and packet limits.
 * saved_option_color, saved_option_draw_mode and saved_option_toggle_flags keep copies of
 * the option_color, draw_mode and toggle_flags values.
 */
void initialize_hardware_and_game_state(void)
{
    GpuContext **draw_buffer_slot = &g_game_work.draw_buffer;
    s32 reply_index;
    GpuContext *draw_buffer;

    SetVideoMode(0);
    CdInit();
    reset_cd_command_retry_state();
    ResetGraph(0);
    init_audio_subsystem();

    sound_set_cd_playback_volume_scale(saved_cd_playback_volume_scale);
    sound_set_sequence_volume_scale(saved_sequence_volume_scale);
    sound_set_voice_gain_scale(saved_voice_gain_scale);

    for (reply_index = 0; reply_index < PAD_REPLY_LENGTH; reply_index++) {
        controller_port_one_reply[reply_index] = 0xFF;
        controller_port_two_reply[reply_index] = 0xFF;
    }
    InitPAD(controller_port_one_reply, PAD_REPLY_LENGTH, controller_port_two_reply, PAD_REPLY_LENGTH);

    StartPAD();
    initialize_memory_card_services(1);
    SetGraphDebug(0);
    InitGeom();

    runtime_dispatch_state.current_entry = 0;
    bzero(&floor_generation_state, sizeof(floor_generation_state));

    reset_game_state_preserving_session_fields();

    {
        u32 option_color = GPU_COLOR_WORD(GPU_POLY_F4 | GPU_CODE_SEMI_TRANS, 0x080808);
        u8 draw_mode, toggle_flags;

        GAME_STATE->options.option_color = option_color;
        saved_option_color = option_color;
        draw_mode = BLEND_ADD;
        GAME_STATE->options.draw_mode = draw_mode;
        saved_option_draw_mode = draw_mode;
        toggle_flags = OPTION_TOGGLE_DEFAULTS;
        GAME_STATE->options.toggle_flags = toggle_flags;
        saved_option_toggle_flags = toggle_flags;
        GAME_STATE->familiar_direction[COLLAR_SLOT_RED] = 5;
        GAME_STATE->message_speed = 0;
        GAME_STATE->familiar_ai_mode[COLLAR_SLOT_RED] = FAMILIAR_SUPPORTS;
    }
    build_cubic_cumulative_table();

    draw_buffer = upper_draw_context;
    if (*draw_buffer_slot == upper_draw_context) {
        draw_buffer++;
    }
    *draw_buffer_slot = draw_buffer;
    draw_buffer->packetCursor = draw_buffer->packets;
    default_textured_quad_color[0] = GPU_COLOR_WORD(GPU_POLY_FT4, COLOR_NEUTRAL);
    reset_scene_sprite_history();

    frame_packet_limit_pointers[0] = upper_frame_packet_limit;
    frame_packet_limit_pointers[1] = lower_frame_packet_limit;
}
