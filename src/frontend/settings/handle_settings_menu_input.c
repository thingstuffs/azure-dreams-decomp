#include "shared/audio_commands.h"
#include "shared/game_state.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "engine/effect/screen_fade.h"
#include "frontend/settings.h"
#include "engine/audio.h"
#include "main/data.h"
#include "slus/data.h"
#include "slus.h"
#include "slus/runtime_saved_state_data.h"
#include "slus/animation_tick_data.h"
#include "slus/saved_volume_scales_data.h"
#include "shared/pad_state.h"

/* Handles the options menu, adjusting audio levels and applying display settings. */
void handle_settings_menu_input(SettingsScreenBody *menu)
{
    GameWork *pad = &g_game_work;
    s32 buttons;
    s32 step;
    s32 value;

    animation_tick_scale = 1;
    switch (menu->state) {
    case 0:
        menu->state++;
        /* fallthrough */
    case 1:
        if (render_screen_fade_decreasing_intensity(&menu->fade) == 0) {
            return;
        }
        menu->timer = 300;
        menu->state++;
        return;
    case 2:
        buttons = pad->pressed_buttons;
        if (buttons & PAD_UP) {
            SD_Call(AUDIO_CURSOR_MOVE);
            menu->row = (menu->row + 6) % 7;
        } else if (buttons & PAD_DOWN) {
            SD_Call(AUDIO_CURSOR_MOVE);
            menu->row = (menu->row + 1) % 7;
        } else if (buttons & (PAD_RIGHT | PAD_LEFT)) {
            if (menu->row == 0) {
                SD_Call(AUDIO_CURSOR_MOVE);
                if (menu->flags & 2) {
                    menu->flags &= ~2;
                } else {
                    menu->flags |= 2;
                }
            }
        }
        buttons = pad->buttons;
        step = -8;
        if (!(buttons & PAD_LEFT)) {
            step = ((buttons & PAD_RIGHT) != 0) * 8;
        }
        if (step != 0) {
            switch (menu->row) {
            case 1:
            case 2:
            case 3:
                value = menu->row - 1;
                volume_slider_levels[value] += step;
                if (volume_slider_levels[value] < 0) {
                    volume_slider_levels[value] = 0;
                } else if (volume_slider_levels[value] > 0x100) {
                    volume_slider_levels[value] = 0x100;
                }
                if (value == 1) {
                    SD_Call(AUDIO_COINS);
                }
                saved_sequence_volume_scale = volume_slider_levels[0] < 0x100 ? volume_slider_levels[0] << 7 : 0x7FFF;
                saved_voice_gain_scale = volume_slider_levels[1] < 0x100 ? volume_slider_levels[1] << 7 : 0x7FFF;
                saved_cd_playback_volume_scale = volume_slider_levels[2] < 0x100 ? volume_slider_levels[2] << 7 : 0x7FFF;
                sound_set_sequence_volume_scale(saved_sequence_volume_scale);
                sound_set_voice_gain_scale(saved_voice_gain_scale);
                sound_set_cd_playback_volume_scale(saved_cd_playback_volume_scale);
                break;
            case 4:
            case 5:
            case 6:
                value = menu->row - 4;
                menu->color_channels[value] += step;
                if (menu->color_channels[value] < 0) {
                    menu->color_channels[value] = 0;
                } else if (menu->color_channels[value] > 0x100) {
                    menu->color_channels[value] = 0x100;
                }
                break;
            }
        }
        if ((pad->buttons & (PAD_L2 | PAD_R1)) == 9 && (pad->pressed_buttons & PAD_R2)) {
            menu->blend_mode = (menu->blend_mode + 1) & 3;
        }
        if (!(pad->pressed_buttons & (PAD_CROSS | PAD_START))) {
            return;
        }
        step = menu->blend_mode << 5;
        value = GAME_STATE->options.option_color & 0xFF000000;
        value += (menu->color_channels[0] < 0x100 ? menu->color_channels[0] : 0xFF) +
                 (menu->color_channels[1] < 0x100 ? menu->color_channels[1] << 8 : 0xFF00) +
                 (menu->color_channels[2] < 0x100 ? menu->color_channels[2] << 16 : 0xFF0000);
        if (GAME_STATE->options.draw_mode != step) {
            runtime_state_restore_requested = 1;
        }
        if (GAME_STATE->options.option_color != value) {
            runtime_state_restore_requested = 1;
        }
        if (menu->flags & 2) {
            if (GAME_STATE->options.toggle_flags & 1) {
                runtime_state_restore_requested = 1;
            }
        } else if (!(GAME_STATE->options.toggle_flags & 1)) {
            runtime_state_restore_requested = 1;
        }
        if (runtime_state_restore_requested == 1) {
            GAME_STATE->options.draw_mode = step;
            object_flag_block.saved_draw_mode = step;
            GAME_STATE->options.option_color = value;
            saved_option_color = value;
            if (menu->flags & 2) {
                GAME_STATE->options.toggle_flags &= ~1;
            } else {
                GAME_STATE->options.toggle_flags |= 1;
            }
            object_flag_block.saved_display_flags = GAME_STATE->options.toggle_flags;
        }
        menu->flags |= 0x8000;
        menu->state++;
        return;
    case 3:
        SD_Call(0x1200);
        menu->fade.elapsed_frames = 0;
        menu->fade.duration = 0x10;
        menu->state++;
        /* fallthrough */
    case 4:
        if (render_screen_fade_increasing_intensity(&menu->fade) == 0) {
            return;
        }
        create_title_menu();
        NODE_MARK_REMOVE(menu);
        return;
    }
}
