#include "shared/monster_ids.h"
#include "shared/item_ids.h"
#include "common.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "shared/dungeon_item_entries.h"
#include "engine/entity.h"
#include "dungeon/player/familiar_record.h"

/* For a Troll familiar carrying a Troll Sword or a Bow Gun, sets entity_spawn_variant_code to 0xF or 0xA
 * respectively. */
void map_familiar_spawn_variant_code(DungeonItemEntry *item)
{
    if (item->subtype == MONSTER_TROLL) {
        FamiliarRecord *entries = familiar_record_storage;
        u8 carried_subtype = entries[item->flags & FAMILIAR_RECORD_MASK].carried_item.subtype;
        u8 mappedCode;

        if (carried_subtype == ITEM_TROLL_SWORD) {
            mappedCode = TROLL_SWORD_SPAWN_VARIANT;
        } else if (carried_subtype == ITEM_BOW_GUN) {
            mappedCode = TROLL_BOW_GUN_MIN_VARIANT;
        } else {
            return;
        }
        entity_spawn_variant_code = mappedCode;
    }
}
