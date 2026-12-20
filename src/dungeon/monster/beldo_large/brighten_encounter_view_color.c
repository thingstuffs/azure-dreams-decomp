#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/monster/beldo_large.h"

/* Increment three dungeon state bytes by two, or set flags when the first reaches 0x80. */
void brighten_encounter_view_color(EncounterDarkenerBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    u8 firstStateByte = g_game_work.view.tint.parts.tint_r;


    if (firstStateByte < 0x80U) {
        g_game_work.view.tint.parts.tint_r = firstStateByte + 2;
        g_game_work.view.tint.parts.tint_g += 2;
        g_game_work.view.tint.parts.tint_b += 2;
        return;
    }

    NODE_HEADER(effect)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}
