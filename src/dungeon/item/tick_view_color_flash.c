#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"

/* Fades the color toward the target, then back to neutral, and marks completion. */
void tick_view_color_flash(ViewColorFlashState *flash)
{
    GameView *view;

    view = &g_game_work.view;
    if (flash->phase == 0) {
        view->tint.parts.r +=
            (flash->target.c.r - view->tint.parts.r) /
            flash->frames_remaining;
        view->tint.parts.g +=
            (flash->target.c.g - view->tint.parts.g) /
            flash->frames_remaining;
        view->tint.parts.b +=
            (flash->target.c.b - view->tint.parts.b) /
            flash->frames_remaining;
        flash->frames_remaining--;
        if (flash->frames_remaining <= 0) {
            flash->frames_remaining = 0x10;
            flash->phase++;
        }
    } else {
        view->tint.parts.r +=
            (COLOR_NEUTRAL_LEVEL - view->tint.parts.r) /
            flash->frames_remaining;
        view->tint.parts.g +=
            (COLOR_NEUTRAL_LEVEL - view->tint.parts.g) /
            flash->frames_remaining;
        view->tint.parts.b +=
            (COLOR_NEUTRAL_LEVEL - view->tint.parts.b) /
            flash->frames_remaining;
        flash->frames_remaining--;
        if (flash->frames_remaining <= 0) {
            view->tint.parts.r = COLOR_NEUTRAL_LEVEL;
            view->tint.parts.g = COLOR_NEUTRAL_LEVEL;
            view->tint.parts.b = COLOR_NEUTRAL_LEVEL;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(flash);
        }
    }
}
