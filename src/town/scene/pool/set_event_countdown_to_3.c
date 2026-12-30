#include "common.h"
#include "town/scene.h"
#include "shared/town_pointees.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

void set_event_countdown_to_3(void) {
    town_scene_root->event_data[TOWN_EVENT_CURSOR_ENTRY].progress.event_countdown = 3;
}
