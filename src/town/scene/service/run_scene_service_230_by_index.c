#include "common.h"
#include "town/scene/service/dispatch_values.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"


/* Dispatches the table entry selected by the current index. */
void run_scene_service_230_by_index(void) {
    town_scene_root->services->callback_230(scene_service_230_values[scene_selection_index]);
}
