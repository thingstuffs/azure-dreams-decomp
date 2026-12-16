#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/data.h"
extern s32 D_800183D0;

/* Stores the selected table value and chains the state's callbacks on the shared buffer. */
void chain_table_value_through_services(void) {
    u8 selected_value;
    u8 *value_table;
    Rec_D_80016000 **state_slot;

    value_table = D_80018348;
    selected_value = value_table[carpenter_cached_row_index * 4];
    state_slot = &town_scene_root;
    D_800183D0 = (s32)selected_value;
    (*state_slot)->services->town_map_set(scene_service_arguments, (*state_slot)->services->CheckBuildBuildingLandNo(selected_value, scene_service_arguments));
}
