#include "dungeon/item/monster_resource_slots_g00325.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "shared/monster_ids.h"


/* Normalize the entry type and increment the matching entry and dungeon counts. */
s32 retain_spawn_resource(s32 entry_type, s16 entry_key) {
    s16 type;
    MonsterResourceSlot *entry;

    type = entry_type;
    if (type == MONSTER_KEWNE_FIRST_VISIT) {
        type = MONSTER_KEWNE;
    }
    entry = find_or_retain_sprite_resource_slot(type, entry_key);
    if (entry != NULL) {
        entry->resource_id = type;
        entry->ref_count++;
        g_dungeon_status.monster_count++;
        return 1;
    }
    return 0;
}
