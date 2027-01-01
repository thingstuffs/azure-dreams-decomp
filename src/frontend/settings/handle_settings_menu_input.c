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

enum {
    SETTINGS_ROW_PARTY_ATTACK = 0,
    SETTINGS_ROW_SEQUENCE = 1,
    SETTINGS_ROW_EFFECTS = 2,
    SETTINGS_ROW_CD = 3,
    SETTINGS_ROW_RED = 4,
    SETTINGS_ROW_GREEN = 5,
    SETTINGS_ROW_BLUE = 6
};
enum {
    SETTINGS_BEGIN = 0,
    SETTINGS_FADE_IN = 1,
    SETTINGS_EDIT = 2,
    SETTINGS_BEGIN_EXIT = 3,
    SETTINGS_FADE_OUT = 4
};

/* Handles the options menu, adjusting audio levels and applying display settings. */
void handle_settings_menu_input(SettingsScreenBody *menu) {
    GameWork *game_work = &g_game_work;
    s32 buttons;
    s32 step_or_mode;
    s32 slider_row_or_color;

    animation_tick_scale = ANIMATION_ONE_FIELD;
    switch (menu->state) {
    case SETTINGS_BEGIN:
        menu->state++;
        /* fallthrough */
    case SETTINGS_FADE_IN:
        if (draw_screen_fade_decreasing_intensity(&menu->fade) == 0) {
            return;
        }
        menu->timer = 300;
        menu->state++;
        return;
    case SETTINGS_EDIT:
        buttons = game_work->controller.pressed;
        if (buttons & PAD_UP) {
            SD_Call(AUDIO_CURSOR_MOVE);
            menu->row = (menu->row + 6) % 7;
        } else if (buttons & PAD_DOWN) {
            SD_Call(AUDIO_CURSOR_MOVE);
            menu->row = (menu->row + 1) % 7;
        } else if (buttons & (PAD_RIGHT | PAD_LEFT)) {
            if (menu->row == SETTINGS_ROW_PARTY_ATTACK) {
                SD_Call(AUDIO_CURSOR_MOVE);
                if (menu->flags & SETTINGS_ALLOW_PARTY_ATTACK) {
                    menu->flags &= ~SETTINGS_ALLOW_PARTY_ATTACK;
                } else {
                    menu->flags |= SETTINGS_ALLOW_PARTY_ATTACK;
                }
            }
        }
        buttons = game_work->controller.held;
        step_or_mode = -8;
        if (!(buttons & PAD_LEFT)) {
            step_or_mode = ((buttons & PAD_RIGHT) != 0) * 8;
        }
        if (step_or_mode != 0) {
            switch (menu->row) {
            case SETTINGS_ROW_SEQUENCE:
            case SETTINGS_ROW_EFFECTS:
            case SETTINGS_ROW_CD:
                slider_row_or_color = menu->row - 1;
                volume_slider_levels[slider_row_or_color] += step_or_mode;
                if (volume_slider_levels[slider_row_or_color] < 0) {
                    volume_slider_levels[slider_row_or_color] = 0;
                } else if (volume_slider_levels[slider_row_or_color] > SETTINGS_SLIDER_MAX) {
                    volume_slider_levels[slider_row_or_color] = SETTINGS_SLIDER_MAX;
                }
                if (slider_row_or_color == SLIDER_EFFECTS) {
                    SD_Call(AUDIO_COINS);
                }
                saved_sequence_volume_scale = volume_slider_levels[SLIDER_SEQUENCE] < SETTINGS_SLIDER_MAX
                                                  ? volume_slider_levels[SLIDER_SEQUENCE] << 7
                                                  : VOLUME_SCALE_UNITY;
                saved_voice_gain_scale = volume_slider_levels[SLIDER_EFFECTS] < SETTINGS_SLIDER_MAX
                                             ? volume_slider_levels[SLIDER_EFFECTS] << 7
                                             : VOLUME_SCALE_UNITY;
                saved_cd_playback_volume_scale = volume_slider_levels[SLIDER_CD] < SETTINGS_SLIDER_MAX
                                                     ? volume_slider_levels[SLIDER_CD] << 7
                                                     : VOLUME_SCALE_UNITY;
                sound_set_sequence_volume_scale(saved_sequence_volume_scale);
                sound_set_voice_gain_scale(saved_voice_gain_scale);
                sound_set_cd_playback_volume_scale(saved_cd_playback_volume_scale);
                break;
            case SETTINGS_ROW_RED:
            case SETTINGS_ROW_GREEN:
            case SETTINGS_ROW_BLUE:
                slider_row_or_color = menu->row - 4;
                menu->color_channels[slider_row_or_color] += step_or_mode;
                if (menu->color_channels[slider_row_or_color] < 0) {
                    menu->color_channels[slider_row_or_color] = 0;
                } else if (menu->color_channels[slider_row_or_color] > SETTINGS_SLIDER_MAX) {
                    menu->color_channels[slider_row_or_color] = SETTINGS_SLIDER_MAX;
                }
                break;
            }
        }
        if ((game_work->controller.held & (PAD_L2 | PAD_R1)) == 9 && (game_work->controller.pressed & PAD_R2)) {
            menu->blend_mode = (menu->blend_mode + 1) & 3;
        }
        if (!(game_work->controller.pressed & (PAD_CROSS | PAD_START))) {
            return;
        }
        step_or_mode = menu->blend_mode << TPAGE_BLEND_SHIFT;
        slider_row_or_color = GAME_STATE->options.option_color & 0xFF000000;
        slider_row_or_color +=
            (menu->color_channels[CHANNEL_RED] < SETTINGS_SLIDER_MAX ? menu->color_channels[CHANNEL_RED]
                                                                     : COLOR_CHANNEL_MAX) +
            (menu->color_channels[CHANNEL_GREEN] < SETTINGS_SLIDER_MAX ? menu->color_channels[CHANNEL_GREEN] << 8
                                                                       : 0xFF00) +
            (menu->color_channels[CHANNEL_BLUE] < SETTINGS_SLIDER_MAX ? menu->color_channels[CHANNEL_BLUE] << 16
                                                                      : 0xFF0000);
        if (GAME_STATE->options.draw_mode != step_or_mode) {
            runtime_state_restore_requested = 1;
        }
        if (GAME_STATE->options.option_color != slider_row_or_color) {
            runtime_state_restore_requested = 1;
        }
        if (menu->flags & SETTINGS_ALLOW_PARTY_ATTACK) {
            if (GAME_STATE->options.toggle_flags & OPTION_PROTECT_PARTY) {
                runtime_state_restore_requested = 1;
            }
        } else if (!(GAME_STATE->options.toggle_flags & OPTION_PROTECT_PARTY)) {
            runtime_state_restore_requested = 1;
        }
        if (runtime_state_restore_requested == 1) {
            GAME_STATE->options.draw_mode = step_or_mode;
            object_flag_block.saved_draw_mode = step_or_mode;
            GAME_STATE->options.option_color = slider_row_or_color;
            saved_option_color = slider_row_or_color;
            if (menu->flags & SETTINGS_ALLOW_PARTY_ATTACK) {
                GAME_STATE->options.toggle_flags &= ~OPTION_PROTECT_PARTY;
            } else {
                GAME_STATE->options.toggle_flags |= OPTION_PROTECT_PARTY;
            }
            object_flag_block.saved_display_flags = GAME_STATE->options.toggle_flags;
        }
        menu->flags |= SETTINGS_CLOSE_CHILDREN;
        menu->state++;
        return;
    case SETTINGS_BEGIN_EXIT:
        SD_Call(AUDIO_SEQUENCE_STOP_REQUEST);
        menu->fade.elapsed_frames = 0;
        menu->fade.duration = 16;
        menu->state++;
        /* fallthrough */
    case SETTINGS_FADE_OUT:
        if (draw_screen_fade_increasing_intensity(&menu->fade) == 0) {
            return;
        }
        create_title_menu();
        NODE_MARK_REMOVE(menu);
        return;
    }
}
