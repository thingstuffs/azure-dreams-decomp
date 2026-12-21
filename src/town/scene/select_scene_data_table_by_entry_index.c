#include "town/scene/data_access.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

#include "town/scene.h"
#include "shared/object_node.h"

/* Stores one of five data tables in monster_hut_entry_table_pointer chosen by the scene root's entry index. */
void select_scene_data_table_by_entry_index(void) {
    switch (town_scene_root->entry_index) {
    case 37:
        monster_hut_entry_table_pointer = D_80016524;
        return;
    case 38:
        monster_hut_entry_table_pointer = D_80016578;
        return;
    case 39:
        monster_hut_entry_table_pointer = D_800165CC;
        return;
    case 40:
        monster_hut_entry_table_pointer = D_80016620;
        return;
    default:
        monster_hut_entry_table_pointer = monster_hut_entry_default_table;
        return;
    }
}
