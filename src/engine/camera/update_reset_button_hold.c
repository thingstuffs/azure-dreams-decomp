#include "shared/pad_state.h"
#include "slus/gp_d92c_owned.h"
#include "slus/data.h"

#include "engine/audio.h"
#include "engine/cd.h"
#include "engine/camera.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "slus.h"

/* Detects a held button combination, waits for sound work, then restores volumes and resets game state. */
int update_reset_button_hold(void)
{
    int trigger_flags;
    int held_flags;
    int flags;
    int saved_setting;
    GameWork *input_state;
    input_state = &g_game_work;
    if (runtime_dispatch_state.flags0F & SCENE_RESET_LOCKED) {
        return 0;
    }
    trigger_flags = input_state->pressed_buttons;
    if (trigger_flags & PAD_SELECT) {
        if (!(input_state->buttons & PAD_START)) {
            camera_shoulder_repeat_latch = 1;
        }
    }
    else if (trigger_flags & PAD_START) {
        if (input_state->buttons & PAD_SELECT) {
            camera_shoulder_repeat_latch = 1;
        }
        else {
            camera_shoulder_repeat_latch = 0;
            camera_shoulder_hold_ticks = 0;
            return 0;
        }
    }
    held_flags = input_state->buttons;
    if (!(held_flags & PAD_SELECT)) {
        camera_shoulder_repeat_latch = 0;
        camera_shoulder_hold_ticks = 0;
        return 0;
    }
    if (camera_shoulder_repeat_latch != 0) {
        if (held_flags & PAD_START) {
            camera_shoulder_hold_ticks += animation_tick_scale;
            if (camera_shoulder_hold_ticks >= 0x169) {
                camera_shoulder_hold_ticks = 0x168;
            }
        }
        else {
            camera_shoulder_hold_ticks = 0;
        }
    }
    if ((0x78 / animation_tick_scale) < camera_shoulder_hold_ticks) {
        camera_shoulder_repeat_latch = 0;
        camera_shoulder_hold_ticks = 0;
        drain_cd_command_queue();
        while (read_sound_mode_blocking_status(SOUND_KIND_STREAM) == SOUND_STATUS_STARTING) {
            service_cd_command_queue();
            service_sound_on_vsync_elapsed_change(2);
        }

        SD_Call(AUDIO_STOP_CD);
        while (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_IDLE) {
            service_cd_command_queue();
            service_sound_on_vsync_elapsed_change(2);
        }

        drain_cd_command_queue();
        request_scene_dispatch_state(SCENE_TITLE);
        saved_setting = (s16)saved_cd_playback_volume_scale;
        flags = runtime_dispatch_state.status_flags;
        runtime_state_restore_requested = 0;
        scene_music_hold = 0;
        dungeon_music_restart_pending = 0;
        runtime_dispatch_state.status_flags = flags & ~SCENE_LOADING_STILL;
        sound_set_cd_playback_volume_scale(saved_setting);
        sound_set_sequence_volume_scale(saved_sequence_volume_scale);
        sound_set_voice_gain_scale(saved_voice_gain_scale);
        SD_Call(AUDIO_STOP_ALL);
        reset_game_state_preserving_session_fields();
        animation_tick_scale = 2;
        return 1;
    }
    return 0;
}

short camera_shoulder_hold_ticks = 0;
short camera_shoulder_repeat_latch = 0;
