#include "common.h"
#include "dungeon/monster/blume.h"

struct ActorRecord *(*const blume_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_blume
};
