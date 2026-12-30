#include "common.h"
#include "dungeon/monster/volcano.h"

/* The jump table of the switch in update_actor_spell_action, listed on its own. This array is not in the file
 * that holds the switch; the real table comes from the switch itself. */
const void *const D_80170838[7] = {
    ((u8 *)update_actor_spell_action + 0x11C),
    ((u8 *)update_actor_spell_action + 0x114),
    ((u8 *)update_actor_spell_action + 0x10C),
    ((u8 *)update_actor_spell_action + 0x124),
    ((u8 *)update_actor_spell_action + 0xCC),
    ((u8 *)update_actor_spell_action + 0xC4),
    ((u8 *)update_actor_spell_action + 0xBC),
};
