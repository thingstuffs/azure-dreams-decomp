#ifndef DUNGEON_PLAYER_FAMILIAR_RECORD_ENTRY_H
#define DUNGEON_PLAYER_FAMILIAR_RECORD_ENTRY_H

#include "common.h"
#include "game.h"
#include "shared/dungeon_item_entries.h"

/* Recall saves the first 0x8C bytes of an actor, ending before the action
 * handler. Fusion copies into an equally sized preview. The slot table
 * can point at this common prefix of a live actor or at a saved entry. */
typedef struct D_800E3E48_Entry {
    u8 pad_00[0x8];
    ActorAbility abilities[3];
    u8 pad_11[2];
    u8 species;
    u32 flags14;
    u8 pad_18[4];
    u32 flags1C;
    u8 pad_20[4];
    u8 mp_fraction;
    u8 mp;
    u8 pad_26[0x1D];
    u8 town_monster_slot;
    u8 unk_44;
    u8 pad_45[3];
    DungeonItemEntry carried_item;
    u8 pad_4C[8];
    s32 status_flags;
    u8 pad_58[0xE];
    u8 max_mp;
    u8 pad_67[0x25];
} D_800E3E48_Entry;

#endif
