#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "engine/item.h"

/* extern decls */


/*
 * Resolves the low five bits of the record code when its first word is set; otherwise returns
 * primary_actor_record.
 */
ActorRecord *resolve_item_record_slot_value(DungeonItemEntry *record)
{
    if (record->subtype != 0) {
        return resolve_familiar_slot_value(record->flags & 0x1F);
    }
    return primary_actor_record;
}
