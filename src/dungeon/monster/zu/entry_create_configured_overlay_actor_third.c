#include "common.h"
#include "dungeon/monster/zu.h"

struct ActorRecord *(*const zu_slot_e_entry_pointer[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    create_configured_overlay_actor_third
};
