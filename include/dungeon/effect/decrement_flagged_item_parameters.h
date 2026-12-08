#ifndef DUNGEON_OVL_1966800_H
#define DUNGEON_OVL_1966800_H
#include "common.h"
#include "m2c_compat.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
/* The module owns a typed entry pointer before this complete code member. */

/* Advance a timed action, spawn its effect, and update completion flags. */
struct SpriteAttachmentEntry;
struct SpriteAttachmentEntry *resolve_record_orientation_or_fallback(struct SpriteAttachmentEntry *, SpriteFrameState *, SVECTOR *, s16);
ObjectNodeHeader *allocate_list_node(s32, void *);
#include "slus.h"
#include "dungeon/effect/attached_sprite_burst.h"
typedef void (*TintedSpriteActionEntry)(TintedSpriteCopySpell *action, ObjectPosition *saved_position);
void decrement_flagged_item_parameters(TintedSpriteCopySpell *action, ObjectPosition *saved_position);
#endif
