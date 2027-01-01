#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/monster/ghosh.h"

/* Raises the view tint by 4 each update until its red reaches 0x80, then marks itself for removal. */
void brighten_scene_tint(GhoshBrightenBody *effect, ObjectPosition *unused_position,
                         SpriteFrameState *unused_sprite) {
    u8 tint_red = g_game_work.view.tint.c.r;

    if (tint_red < COLOR_NEUTRAL_LEVEL) {
        g_game_work.view.tint.c.r = tint_red + 4;
        g_game_work.view.tint.c.g += 4;
        g_game_work.view.tint.c.b += 4;
        return;
    }

    NODE_MARK_REMOVE(effect);
}
