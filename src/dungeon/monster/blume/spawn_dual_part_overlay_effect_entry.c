#include "common.h"
#include "dungeon/monster/blume.h"

struct ActorRecord *(*const blume_slot_g_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_blume_actor
};
