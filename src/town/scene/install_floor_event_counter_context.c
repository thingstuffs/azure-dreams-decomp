#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/scene.h"
#include "town/data.h"

void install_floor_event_counter_context(void) {
    TownResourceContext *context;

    birth_step_data_slot._0 = &scene_mode_event_data[0];
    context = town_scene_root;
    context->position->default_script = &birth_floor_event_default_script[0];
    ((CallbackEntry *)context->event_data)[context->entry_index].callback = begin_town_rain_step;
}
