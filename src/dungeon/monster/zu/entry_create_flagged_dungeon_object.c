#include "common.h"
#include "dungeon/monster/zu.h"

struct ActorRecord *(*const zu_slot_b_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    create_flagged_dungeon_object
};
