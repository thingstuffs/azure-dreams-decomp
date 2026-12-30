#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/player.h"

/* Store the familiar's formation offset relative to the player's facing. */
void set_familiar_formation_offset(s32 entry_index, s8 approach_direction) {

    dungeon_player_actor->actor.tail.player.familiars[(s16)entry_index]->creature.approach_direction =
        approach_direction;
}
