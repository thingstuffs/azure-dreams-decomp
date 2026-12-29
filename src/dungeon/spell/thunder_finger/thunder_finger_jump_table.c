#include "common.h"
#include "dungeon/effect/particle/create_display_spawner_effect.h"


/* Jump table of the switch in update_thunder_finger_spell. */
const void *const D_80024048[5] __attribute__((aligned(4))) = {
    ((u8 *)update_thunder_finger_spell + 0x64),
    ((u8 *)update_thunder_finger_spell + 0xE8),
    ((u8 *)update_thunder_finger_spell + 0x200),
    ((u8 *)update_thunder_finger_spell + 0x80C),
    ((u8 *)update_thunder_finger_spell + 0xBA0)
};
