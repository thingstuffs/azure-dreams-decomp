#include "shared/town_pointees.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"





/* Add one to the event countdown in the town's event cursor entry. */
void increment_event_cursor_counter(void) {
    TownProgressEntry *counter_record;

    counter_record = &town_scene_root->event_data[TOWN_EVENT_CURSOR_ENTRY];
    counter_record->progress.event_countdown++;
}
