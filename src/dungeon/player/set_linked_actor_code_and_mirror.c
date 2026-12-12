#include "shared/game_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/player.h"


/* Set the indexed object value and its mirrored table entry. */
void set_linked_actor_code_and_mirror(s16 object_index, s16 value) {
    s32 object_offset = object_index * 4;
    ActorRecord *object = *(ActorRecord **)(object_offset + 0xAC + (u8 *)dungeon_actor_ring_anchor);
    object->ai_mode = value;

    GAME_STATE->familiar_ai_mode[object_index] = value & 0xFF;
}
