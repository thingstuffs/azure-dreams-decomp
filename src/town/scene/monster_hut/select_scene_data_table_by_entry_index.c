#include "town/data.h"
#include "town/scene/data_access.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

#include "town/scene.h"
#include "shared/object_node.h"

/* Stores one of five data tables in monster_hut_active_sets chosen by the scene root's entry index. */
void select_scene_data_table_by_entry_index(void) {
    switch (town_scene_root->entry_index) {
    case 37:
        monster_hut_active_sets = monster_hut_entry_37_object_sets;
        return;
    case 38:
        monster_hut_active_sets = monster_hut_entry_38_object_sets;
        return;
    case 39:
        monster_hut_active_sets = monster_hut_entry_39_object_sets;
        return;
    case 40:
        monster_hut_active_sets = monster_hut_entry_40_object_sets;
        return;
    default:
        monster_hut_active_sets = monster_hut_default_object_sets;
        return;
    }
}
