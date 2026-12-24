#include "common.h"
#include "dungeon/monster/zu.h"

struct ActorRecord *(*const zu_slot_c_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    create_masked_effect_node
};
