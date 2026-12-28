#include "shared/game_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/player.h"


/* Set the indexed object value and its mirrored table entry. */
void set_familiar_ai_mode(s16 object_index, s16 ai_mode) {
    s32 slot = object_index;
    ActorRecord *object = dungeon_player_actor->tail.player.familiars[slot];
    object->creature.ai_mode = ai_mode;

    GAME_STATE->familiar_ai_mode[object_index] = ai_mode & 0xFF;
}
