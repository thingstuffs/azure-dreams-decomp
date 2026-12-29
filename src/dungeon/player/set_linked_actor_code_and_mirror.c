#include "shared/game_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/player.h"


/* Set the selected familiar's AI mode and copy its low byte into the matching game state slot. */
void set_familiar_ai_mode(s16 object_index, s16 ai_mode) {
    s32 slot = object_index;
    ActorRecord *familiar = dungeon_player_actor->actor.tail.player.familiars[slot];
    familiar->creature.ai_mode = ai_mode;

    GAME_STATE->familiar_ai_mode[object_index] = ai_mode & 0xFF;
}
