#include "common.h"
#include "town/scene/state_data.h"

/* Race tickets: one ticket less. */
void decrease_race_ticket_count(void) {
    scene_selection_index--;
}
