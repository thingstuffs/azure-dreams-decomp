#include "common.h"
#include "dungeon/monster/dreamin.h"


struct ActorRecord *(*const dreamin_slot_f_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_dreamin_in_slot_f
};
