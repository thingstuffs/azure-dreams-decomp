#include "common.h"
#include "town/scene/service/dispatch_values.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"


/* Calls the town service set_user_name_win with the value of the current selection. */
void set_user_name_win_to_ticket_count(void) {
    town_scene_root->services->set_user_name_win(scene_service_230_values[scene_selection_index]);
}
