#include "common.h"
#include "dungeon/monster/tyrant/spawn.h"

struct ActorRecord *(*const tyrant_slot_c_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    update_variant_part_brightness
};
