#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/monster/ghosh.h"

/* Raises the view tint by 4 each update until its red reaches 0x80, then marks itself for removal. */
void brighten_scene_tint(GhoshBrightenBody *effect, ObjectPosition *unused_position, SpriteFrameState *unused_sprite)
{
    u8 state_value = g_game_work.view.tint.parts.r;

    if (state_value < COLOR_NEUTRAL_LEVEL) {
        g_game_work.view.tint.parts.r = state_value + 4;
        g_game_work.view.tint.parts.g += 4;
        g_game_work.view.tint.parts.b += 4;
        return;
    }

    NODE_MARK_REMOVE(effect);
}
