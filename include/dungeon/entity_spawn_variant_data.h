#ifndef DUNGEON_ENTITY_SPAWN_VARIANT_DATA_H
#define DUNGEON_ENTITY_SPAWN_VARIANT_DATA_H

#include "common.h"

/* Resident spawn variant byte at 0x800E2968. */
extern u8 entity_spawn_variant_code;

/* Troll weapon selection ranges and saved weapon codes in entity_spawn_variant_code. */
enum TrollSpawnVariant {
    TROLL_BOW_GUN_MIN_VARIANT = 10, /* First code of the bow gun; lower ones stand for the hammer */
    TROLL_SWORD_MIN_VARIANT = 13, /* Use a Troll Sword from this code upward for a wild Troll or familiar */
    TROLL_SWORD_SPAWN_VARIANT = 0xF, /* Restore a sword-carrying Troll with a code in the sword range */
};

#endif
