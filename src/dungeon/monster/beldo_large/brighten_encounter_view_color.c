#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/monster/beldo_large.h"

/* Brighten the view tint a step each frame until red reaches COLOR_NEUTRAL_LEVEL, then mark the effect for removal. */
void brighten_encounter_view_color(EncounterDarkenerBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 tint_red = g_game_work.view.tint.c.r;

    if (tint_red < COLOR_NEUTRAL_LEVEL) {
        g_game_work.view.tint.c.r = tint_red + 2;
        g_game_work.view.tint.c.g += 2;
        g_game_work.view.tint.c.b += 2;
        return;
    }

    NODE_MARK_REMOVE(effect);
}
