#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/monster/beldo_large.h"


/* Lower the view tint until the darkener can be retired. */
void darken_encounter_view_color(EncounterDarkenerBody *effect)
{
    if (g_game_work.view.tint.parts.tint_r >= 0x3D) {
        g_game_work.view.tint.parts.tint_r -= 2;
        g_game_work.view.tint.parts.tint_g -= 2;
        g_game_work.view.tint.parts.tint_b -= 2;
        return;
    }

    NODE_HEADER(effect)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}
