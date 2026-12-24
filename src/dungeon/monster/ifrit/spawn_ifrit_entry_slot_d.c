#include "common.h"
#include "dungeon/monster/ifrit.h"


struct ActorRecord *(*const ifrit_slot_d_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_ifrit_slot_d
};
