#include "common.h"
#include "dungeon/monster/beldo.h"

struct ActorRecord *(*const beldo_slot_g_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_beldo_at_tile
};
