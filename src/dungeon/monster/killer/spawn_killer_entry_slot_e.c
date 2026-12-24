#include "common.h"
#include "dungeon/monster/killer.h"

struct ActorRecord *(*const killer_slot_e_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_killer_slot_e
};
