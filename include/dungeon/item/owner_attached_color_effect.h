#ifndef DUNGEON_ITEM_OWNER_ATTACHED_COLOR_EFFECT_H
#define DUNGEON_ITEM_OWNER_ATTACHED_COLOR_EFFECT_H

#include "common.h"
#include "shared/entity.h"

/* create_owner_attached_color_effect installs the two-phase tint updater. */
typedef struct OwnerAttachedColorBody {
    ActorRecord *owner;
    u8 pad_04[4];
    s16 phase;
    u16 owner_facing;
    s16 ticks_left;
} OwnerAttachedColorBody;

#endif
