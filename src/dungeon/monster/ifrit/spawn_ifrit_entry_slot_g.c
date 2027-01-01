#include "common.h"
#include "dungeon/monster/ifrit.h"

struct ActorRecord *(*const ifrit_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_ifrit
};
