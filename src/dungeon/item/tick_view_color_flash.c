#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"

/* Fades the color toward the target, then back to neutral, and marks completion. */
void tick_view_color_flash(ViewColorFlashState *flash) {
    GameView *view;

    view = &g_game_work.view;
    if (flash->phase == VIEW_FLASH_TO_TARGET) {
        view->tint.c.r +=
            (flash->target.c.r - view->tint.c.r) /
            flash->frames_remaining;
        view->tint.c.g +=
            (flash->target.c.g - view->tint.c.g) /
            flash->frames_remaining;
        view->tint.c.b +=
            (flash->target.c.b - view->tint.c.b) /
            flash->frames_remaining;
        flash->frames_remaining--;
        if (flash->frames_remaining <= 0) {
            flash->frames_remaining = 16;
            flash->phase++;
        }
    } else {
        view->tint.c.r +=
            (COLOR_NEUTRAL_LEVEL - view->tint.c.r) /
            flash->frames_remaining;
        view->tint.c.g +=
            (COLOR_NEUTRAL_LEVEL - view->tint.c.g) /
            flash->frames_remaining;
        view->tint.c.b +=
            (COLOR_NEUTRAL_LEVEL - view->tint.c.b) /
            flash->frames_remaining;
        flash->frames_remaining--;
        if (flash->frames_remaining <= 0) {
            view->tint.c.r = COLOR_NEUTRAL_LEVEL;
            view->tint.c.g = COLOR_NEUTRAL_LEVEL;
            view->tint.c.b = COLOR_NEUTRAL_LEVEL;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(flash);
        }
    }
}
