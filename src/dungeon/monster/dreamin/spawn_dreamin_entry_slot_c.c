#include "common.h"
#include "dungeon/monster/dreamin.h"

struct ActorRecord *(*const dreamin_slot_c_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    damp_effect_motion_and_fade_sprite
};
