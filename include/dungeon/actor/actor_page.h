#ifndef DUNGEON_ACTOR_ACTOR_PAGE_H
#define DUNGEON_ACTOR_ACTOR_PAGE_H

#include "common.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"

/* Setup points dungeon_actor_ring_anchor at the start of the player body.
 * Some routines address it through the page base at 0x800E0000. */
typedef struct DungeonActorPage {
    u8 pad_00[0x296C];
    s32 floor_flags;
    u8 pad_2970[0xD58];
    DungeonItemPosition ground_item_positions[64];
    u8 pad_39C8[0x308];
    u8 button_latch; /* the byte dungeon_button_latch names: set by the first button press while the log flag 4 is set, so the scene request is made once */
    u8 pad_3CD1[0xAB];
    PlayerRecord *player;
    u8 pad_3D80[0x68];
    ObjectNodeHeader *update_cursor;
} DungeonActorPage;

/* The carried slot starts at 0x80081484. The removal summary is object_flag_block.flags at 0x800814A0. */
typedef struct DungeonObjectFlagPage {
    u8 pad_00[0xAA0];
    u8 pending_sound;
    u8 pad_AA1[0x9CD];
    s16 room_count;
    u8 pad_1470[0x14];
    DungeonItemEntry held_item;
    u8 pad_1488[0x18];
    ObjectFlagBlock objects;
} DungeonObjectFlagPage;

#endif
