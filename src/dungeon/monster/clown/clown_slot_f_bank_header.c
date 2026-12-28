#include "dungeon/monster/clown.h"

const struct {
    struct ActorRecord *(*spawn)(s16, s16, s16, s16);
    u32 padding;
} clown_slot_f_bank_header = {
    spawn_clown,
    0,
};
