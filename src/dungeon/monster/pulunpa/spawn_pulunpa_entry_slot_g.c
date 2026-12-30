#include "common.h"
#include "dungeon/monster/pulunpa.h"

struct ActorRecord *(*const pulunpa_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_pulunpa
};
