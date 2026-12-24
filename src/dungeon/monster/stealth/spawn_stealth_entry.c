#include "common.h"
#include "dungeon/monster/stealth.h"


struct ActorRecord *(*const stealth_slot_a_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_stealth_slot_a
};
