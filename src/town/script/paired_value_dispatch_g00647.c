/* Paired value dispatch. */
#include "town/script/sync_resident_flags_with_hut_familiars.h"
#include "town/scene.h"
#include "town/scene/hooks.h"
#include "engine/object.h"
#include "shared/item_ids.h"
#include "shared/game_state.h"

/* Clear the paired flags, create an object that runs sync_resident_flags_with_hut_familiars and return -1. */
s32 clear_paired_flags_and_install_handler(void) {
    ObjectNodeHeader *object;

    clear_paired_resident_flags();
    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        object->update_callback = update_resident_flags_node;
    }
    return -1;
}

/* Clear both flags for an empty hut slot. Set only the second for a familiar taken from the hut, and only the first
 * for any other occupied slot. */
void sync_resident_flags_with_hut_familiars(void) {
    s32 i = 0;
    u8 entry_kind;
    if (paired_scene_flag_ids[0] != 0) {
        do {
            entry_kind = GAME_STATE->town_monster_entries[i].kind;
            if (entry_kind != ITEM_KIND_NONE) {
                if (entry_kind == ITEM_KIND_FAMILIAR && GAME_STATE->town_monsters[i].taken_from_hut != 0) {
                    clear_resident_bitmap_bit(paired_scene_flag_ids[i]);
                    set_resident_bitmap_bit(scene_resident_flag_ids[i]);
                } else {
                    set_resident_bitmap_bit(paired_scene_flag_ids[i]);
                    clear_resident_bitmap_bit(scene_resident_flag_ids[i]);
                }
            } else {
                clear_resident_bitmap_bit(paired_scene_flag_ids[i]);
                clear_resident_bitmap_bit(scene_resident_flag_ids[i]);
            }
            i++;
        } while (paired_scene_flag_ids[i] != 0);
    }
}

/* Clear both resident flags in each pair until the first list reaches zero. */
void clear_paired_resident_flags(void) {

    if (paired_scene_flag_ids[0] != 0) {
        s32 entryIndex;

        for (entryIndex = 0; paired_scene_flag_ids[entryIndex] != 0; entryIndex++) {
            clear_resident_bitmap_bit(paired_scene_flag_ids[entryIndex]);
            clear_resident_bitmap_bit(scene_resident_flag_ids[entryIndex]);
        }
    }
}
