#include "common.h"
#include "dungeon/monster/beldo.h"

struct ActorRecord *(*const beldo_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_beldo
};
