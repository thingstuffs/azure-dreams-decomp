#include "common.h"
#include "town/scene/state_data.h"
#include "town.h"

/* Race tickets: one ticket more. */
void increase_race_ticket_count(void) {
    scene_selection_index++;
}
