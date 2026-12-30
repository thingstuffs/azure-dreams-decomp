#include "shared/pad_state.h"
#include "engine/scene/transition_audio_and_timing.h"
#include "slus/data.h"

#include "engine/audio.h"
#include "engine/cd.h"
#include "engine/camera.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "slus.h"

/* When the armed Select and Start hold passes the threshold, stop CD playback and wait for it to go idle. Request
 * the title scene, restore volumes and reset game state. */
int reset_to_title_on_select_start_hold(void)
{
    int trigger_flags;
    int held_flags;
    int status_flags;
    int cd_volume_scale;
    GameWork *input_state;
    input_state = &g_game_work;
    if (runtime_dispatch_state.control_flags & SCENE_RESET_LOCKED) {
        return 0;
    }
    trigger_flags = input_state->controller.pressed;
    if (trigger_flags & PAD_SELECT) {
        if (!(input_state->controller.held & PAD_START)) {
            reset_combo_armed = 1;
        }
    }
    else if (trigger_flags & PAD_START) {
        if (input_state->controller.held & PAD_SELECT) {
            reset_combo_armed = 1;
        }
        else {
            reset_combo_armed = 0;
            reset_combo_hold_ticks = 0;
            return 0;
        }
    }
    held_flags = input_state->controller.held;
    if (!(held_flags & PAD_SELECT)) {
        reset_combo_armed = 0;
        reset_combo_hold_ticks = 0;
        return 0;
    }
    if (reset_combo_armed != 0) {
        if (held_flags & PAD_START) {
            reset_combo_hold_ticks += animation_tick_scale;
            if (reset_combo_hold_ticks >= 0x169) {
                reset_combo_hold_ticks = 0x168;
            }
        }
        else {
            reset_combo_hold_ticks = 0;
        }
    }
    if ((0x78 / animation_tick_scale) < reset_combo_hold_ticks) {
        reset_combo_armed = 0;
        reset_combo_hold_ticks = 0;
        drain_cd_command_queue();
        while (read_sound_mode_blocking_status(SOUND_KIND_STREAM) == SOUND_STATUS_STARTING) {
            service_cd_command_queue();
            service_sound_on_vsync_elapsed_change(SOUND_VSYNC_WIDE_ID);
        }

        SD_Call(AUDIO_STOP_CD);
        while (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_IDLE) {
            service_cd_command_queue();
            service_sound_on_vsync_elapsed_change(SOUND_VSYNC_WIDE_ID);
        }

        drain_cd_command_queue();
        request_scene_dispatch_state(SCENE_TITLE);
        cd_volume_scale = (s16)saved_cd_playback_volume_scale;
        status_flags = runtime_dispatch_state.status_flags;
        runtime_state_restore_requested = 0;
        scene_music_hold = SCENE_MUSIC_FREE;
        dungeon_music_restart_pending = 0;
        runtime_dispatch_state.status_flags = status_flags & ~SCENE_LOADING_STILL;
        sound_set_cd_playback_volume_scale(cd_volume_scale);
        sound_set_sequence_volume_scale(saved_sequence_volume_scale);
        sound_set_voice_gain_scale(saved_voice_gain_scale);
        SD_Call(AUDIO_STOP_ALL);
        reset_game_state_preserving_session_fields();
        animation_tick_scale = 2;
        return 1;
    }
    return 0;
}

short reset_combo_hold_ticks = 0;
short reset_combo_armed = 0;
