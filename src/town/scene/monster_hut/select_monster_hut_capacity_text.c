#include "town/data.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"
#include "shared/monster_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/dialogue.h"
#include "shared/town_root.h"

/* For a selected Kewne familiar, use the capacity message in scene 0x25 or when no slot is free outside scene 0x29.
 * Otherwise use the default message. */
u8 *select_monster_hut_capacity_text(void) {
    DungeonItemEntry *item;

    item = town_scene_root->services->get_target_itemp(0);
    if (item != NULL && item->subtype == MONSTER_KEWNE && item->kind == ITEM_KIND_FAMILIAR) {
        if (town_scene_root->services->sarch_koyaw_free(0) == -1) {
            if (town_scene_root->entry_index != 0x29) {
                return monster_hut_capacity_message;
            }
        }
        if (town_scene_root->entry_index == 0x25) {
            return monster_hut_capacity_message;
        }
    }
    return monster_hut_default_message;
}
