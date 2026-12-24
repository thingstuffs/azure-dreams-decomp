#include "common.h"
#include "dungeon/monster/mandara.h"

struct ActorRecord *(*const mandara_slot_f_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    create_mandara_actor_with_parts
};
