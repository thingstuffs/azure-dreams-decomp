#include "common.h"
#include "dungeon/monster/zu.h"

/* entry; owner: dungeon/func_80FAB000. */
void *(*const zu_slot_a_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    create_actor_kind_object
};
