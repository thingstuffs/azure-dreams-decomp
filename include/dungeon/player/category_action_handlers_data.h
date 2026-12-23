#ifndef DUNGEON_PLAYER_CATEGORY_ACTION_HANDLERS_DATA_H
#define DUNGEON_PLAYER_CATEGORY_ACTION_HANDLERS_DATA_H

#include "common.h"

struct ActorRecord;
struct DungeonItemEntry;
struct DroppedObjectMotionBody;

/* One item action, selected by the entry's kind (row) and subtype (column).
 * target: the actor the item acts on. advance_category_action_callback re-enters
 *   the handler with the KSEG1 alias of its context actor (KSEG1_BASE in dungeon/item.h), so that a handler's
 *   `target == dungeon_actor_ring_anchor` deferral test fails the second time.
 * item: the item entry being used.
 * mode: as the callers pass it: 3 from the item menu, 0x15 from the familiar item
 *   commands and the target-selection menu, 0xD from a thrown item's hit, 0 on the
 *   deferred re-entry.
 * thrown: the thrown item's body on mode 0xD (update_dropped_object_motion), else 0;
 *   handlers only forward it to resolve_item_attack.
 * Handlers that read fewer arguments declare a prefix of this list. The handler is
 * s32 (*)(ActorRecord *target, DungeonItemEntry *item, s16 mode, DroppedObjectMotionBody *thrown),
 * spelled out where the two callers build it from a table word. */

/* Bank-tagged category action words at 0x800DD6B8: the high byte is a bank tag,
 * the low 24 bits a handler address, so the rows stay words. */
extern u32 *dungeon_category_action_handlers[];

#endif
