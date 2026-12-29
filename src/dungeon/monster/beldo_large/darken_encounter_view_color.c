#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/monster/beldo_large.h"


/* Lower all three tint channels by two per tick until red falls below 61, then remove the effect. */
void darken_encounter_view_color(EncounterDarkenerBody *effect)
{
    if (g_game_work.view.tint.parts.r >= 0x3D) {
        g_game_work.view.tint.parts.r -= 2;
        g_game_work.view.tint.parts.g -= 2;
        g_game_work.view.tint.parts.b -= 2;
        return;
    }

    NODE_MARK_REMOVE(effect);
}
