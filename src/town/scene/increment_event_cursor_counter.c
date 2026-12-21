#include "shared/town_pointees.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"





/* Increment the byte counter in the record at offset 0x68. */
void increment_event_cursor_counter(void) {
    TownProgressEntry *counter_record;

    counter_record = &town_scene_root->event_data[TOWN_EVENT_CURSOR_ENTRY];
    counter_record->event_countdown = (u8) (counter_record->event_countdown + 1);
}
