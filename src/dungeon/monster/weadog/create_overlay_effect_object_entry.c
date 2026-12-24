#include "common.h"
#include "dungeon/monster/weadog.h"

struct ActorRecord *(*const weadog_slot_g_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_weadog_actor
};
