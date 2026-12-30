#include "common.h"
#include "shared/game_work.h"
#include "town/map.h"
#include "town/player.h"
#include "town/data.h"

enum {
    VIEW_GRAY_IDLE = 0,
    VIEW_GRAY_SET_BLACK = 1,
    VIEW_GRAY_SET_DIM = 2,
    VIEW_GRAY_FADE_NEUTRAL = 3,
    VIEW_GRAY_FADE_BLACK = 4,
    VIEW_GRAY_FADE_DIM = 5
};

/* Applies a pending intensity change to three channels and clears completed state. */
void update_view_gray_level(void) {
    s32 target_level;
    GameWork *game_work;
    u32 change_mode;
    s32 level;

    game_work = &g_game_work;
    if (view_gray_command[0] == 0) {
        return;
    }
    change_mode = view_gray_command[0];
    switch (change_mode) {
    case VIEW_GRAY_IDLE:
        game_work->view.tint.parts.r = COLOR_NEUTRAL_LEVEL;
        game_work->view.tint.parts.g = COLOR_NEUTRAL_LEVEL;
        game_work->view.tint.parts.b = COLOR_NEUTRAL_LEVEL;
        view_gray_command[0] = 0;
        return;

    case VIEW_GRAY_SET_BLACK:
        game_work->view.tint.parts.r = 0;
        game_work->view.tint.parts.g = 0;
        game_work->view.tint.parts.b = 0;
        view_gray_command[0] = 0;
        return;

    case VIEW_GRAY_SET_DIM:
        game_work->view.tint.parts.r = 0x40;
        game_work->view.tint.parts.g = 0x40;
        game_work->view.tint.parts.b = 0x40;
        view_gray_command[0] = 0;
        return;

    case VIEW_GRAY_FADE_NEUTRAL:
        target_level = COLOR_NEUTRAL_LEVEL;
        break;

    case VIEW_GRAY_FADE_BLACK:
        target_level = 0;
        break;

    case VIEW_GRAY_FADE_DIM:
        target_level = 0x40;
        break;

    default:
        return;
    }

    target_level &= 0xFF;
    level = step_angle_toward(game_work->view.tint.parts.r, target_level, 8);
    game_work->view.tint.parts.r = level;
    game_work->view.tint.parts.g = level;
    game_work->view.tint.parts.b = level;
    if ((level & 0xFF) == target_level) {
        view_gray_command[0] = 0;
    }
}
