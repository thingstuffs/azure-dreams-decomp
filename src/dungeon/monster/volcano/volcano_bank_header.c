#include "dungeon/monster/volcano.h"

const struct {
    struct ActorRecord *(*spawn)(s16, s16, s16, s16);
    u32 padding;
} volcano_bank_header = {
    spawn_volcano_slot_g,
    0,
};
