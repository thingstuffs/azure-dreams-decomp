#include "dungeon/item/monster_resource_slots_g00325.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "shared/monster_ids.h"


/* Retain a monster's sprite resource for a slot type and count the monster; the first-visit Kewne counts as Kewne.
 * Returns 1, or 0 without a slot. */
s32 retain_spawn_resource(s32 species, s16 slot_type) {
    s16 resource_id;
    MonsterResourceSlot *entry;

    resource_id = species;
    if (resource_id == MONSTER_KEWNE_FIRST_VISIT) {
        resource_id = MONSTER_KEWNE;
    }
    entry = find_or_retain_sprite_resource_slot(resource_id, slot_type);
    if (entry != NULL) {
        entry->resource_id = resource_id;
        entry->ref_count++;
        g_dungeon_status.monster_count++;
        return 1;
    }
    return 0;
}
