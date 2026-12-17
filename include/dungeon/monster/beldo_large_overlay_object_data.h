#ifndef DUNGEON_MONSTER_BELDO_LARGE_OVERLAY_OBJECT_DATA_H
#define DUNGEON_MONSTER_BELDO_LARGE_OVERLAY_OBJECT_DATA_H

#include "common.h"
#include "shared/object_node.h"

/* The overlay work area; its node slots are the named words below. */
extern u8 encounter_overlay_work[];

/* Object node slots at 0x80175D58; slot 1 is the named word at 0x80175D5C. */
extern ObjectNodeHeader *encounter_object_slots[];

/* The encounter overlay's object node pointer at 0x80175D5C. */
extern ObjectNodeHeader *encounter_overlay_object[];

extern struct RECT beldo_burst_sprite_clip_rect;

#endif
