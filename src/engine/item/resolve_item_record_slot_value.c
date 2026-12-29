#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "engine/item.h"


/* If the item subtype is nonzero, use the low five flag bits to find the familiar. Otherwise return the player. */
ActorRecord *get_familiar_item_actor(DungeonItemEntry *item)
{
    if (item->subtype != 0) {
        return resolve_familiar_slot_value(item->flags & FAMILIAR_RECORD_MASK);
    }
    return primary_actor_record;
}
