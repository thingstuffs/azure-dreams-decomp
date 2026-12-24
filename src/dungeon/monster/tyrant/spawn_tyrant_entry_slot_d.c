#include "common.h"
#include "dungeon/monster/tyrant/spawn.h"

struct ActorRecord *(*const tyrant_slot_d_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_tyrant_in_slot_d
};
