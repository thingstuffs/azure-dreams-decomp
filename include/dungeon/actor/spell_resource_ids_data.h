#ifndef DUNGEON_ACTOR_SPELL_RESOURCE_IDS_DATA_H
#define DUNGEON_ACTOR_SPELL_RESOURCE_IDS_DATA_H

#include "common.h"

/* Effect modules of the spells put on a weapon that depend on the hand (resolve_spell_effect_resource_id); a module below 0x32
 * would be that of a spell cast by a monster, spell id - 1. */
enum WeaponSpellModule {
    SPELL_MODULE_FLAY_FINGER = 0x32,
    SPELL_MODULE_FLAME_SWORD = 0x33,
    SPELL_MODULE_ICE_FINGER = 0x39,
    SPELL_MODULE_BLIZZARD_SWORD = 0x3A,
    SPELL_MODULE_THUNDER_FINGER = 0x40,
    SPELL_MODULE_WIND_CUTTER = 0x42,
};

/* The module of each spell when it is put on the weapon: 49 bytes before the next spell table. */
extern u8 spell_resource_ids[49];

/* create_actor_spell_effect copies the variant byte from the spell record here. */
extern u8 current_spell_effect_variant;

#endif
