#include "common.h"
#include "town/scene/service/dispatch_values.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"


/* Dispatches the table entry selected by the current index. */
s32 run_scene_service_230_by_index(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    return town_scene_root->services->set_user_name_win(scene_service_230_values[scene_selection_index]);
}
