#ifndef DUNGEON_PLAYER_CATEGORY_ACTION_HANDLERS_DATA_H
#define DUNGEON_PLAYER_CATEGORY_ACTION_HANDLERS_DATA_H

#include "common.h"

struct ActorRecord;
struct DungeonItemEntry;
struct DroppedObjectMotionBody;

/* One item action, selected by the entry's kind - 1 (row) and subtype - 1 (column).
 * target: the actor the item acts on. advance_category_action_callback re-enters
 *   the handler with ITEM_TARGET_RESUMED of its context actor (dungeon/item.h), so that a handler's
 *   `target == &dungeon_player_actor->actor` deferral test fails the second time.
 * item: the item entry being used.
 * mode: as the callers pass it: 3 from the item menu, 0x15 from the familiar item
 *   commands and the target-selection menu, 0xD from a thrown item's hit, 0 on the
 *   deferred re-entry.
 * thrown: the thrown item's body on mode 0xD (update_thrown_or_dropped_item), else 0;
 *   handlers only forward it to resolve_item_attack.
 * Handlers that read fewer arguments declare a prefix of this list. The handler is
 * s32 (*)(ActorRecord *target, DungeonItemEntry *item, s16 mode, DroppedObjectMotionBody *thrown),
 * spelled out where the two callers build it from a table word. */

/* Bank-tagged category action words at 0x800DD6B8: the high byte is a bank tag,
 * the low 24 bits a handler address, so the rows stay words. */
extern u32 *dungeon_category_action_handlers[];

/* A dungeon_category_action_handlers word combines a bank tag and a handler address. */
enum ItemHandlerField {
    ITEM_HANDLER_BANK_SHIFT = 0x18, /* Shift the high byte down to read the optional one-based bank tag */
    ITEM_HANDLER_ADDRESS_MASK = 0xFFFFFF, /* Keep the low address bits before restoring the cached segment bit */
};

#endif
