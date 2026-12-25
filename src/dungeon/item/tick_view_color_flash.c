#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"

/* Fades the color toward the target, then back to neutral, and marks completion. */
void tick_view_color_flash(ViewColorFlashState *state)
{
    GameView *color_state;

    color_state = &g_game_work.view;
    if (state->phase == 0) {
        color_state->tint.parts.r +=
            (state->target.c.r - color_state->tint.parts.r) /
            state->frames_remaining;
        color_state->tint.parts.g +=
            (state->target.c.g - color_state->tint.parts.g) /
            state->frames_remaining;
        color_state->tint.parts.b +=
            (state->target.c.b - color_state->tint.parts.b) /
            state->frames_remaining;
        state->frames_remaining--;
        if (state->frames_remaining <= 0) {
            state->frames_remaining = 0x10;
            state->phase++;
        }
    } else {
        color_state->tint.parts.r +=
            (COLOR_NEUTRAL_LEVEL - color_state->tint.parts.r) /
            state->frames_remaining;
        color_state->tint.parts.g +=
            (COLOR_NEUTRAL_LEVEL - color_state->tint.parts.g) /
            state->frames_remaining;
        color_state->tint.parts.b +=
            (COLOR_NEUTRAL_LEVEL - color_state->tint.parts.b) /
            state->frames_remaining;
        state->frames_remaining--;
        if (state->frames_remaining <= 0) {
            color_state->tint.parts.r = COLOR_NEUTRAL_LEVEL;
            color_state->tint.parts.g = COLOR_NEUTRAL_LEVEL;
            color_state->tint.parts.b = COLOR_NEUTRAL_LEVEL;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(state);
        }
    }
}
