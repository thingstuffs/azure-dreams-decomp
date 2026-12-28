#include "dungeon/monster/nyuel.h"

const struct {
    ActorRecord *(*spawn)(s16, s16, s16, s16);
    u32 padding;
} nyuel_bank_header = {
    spawn_nyuel,
    0,
};
