#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"

/* Race tickets: sets the count back to one, the first number that set_user_name_win_to_ticket_count shows. */
void reset_race_ticket_count(void) {
    scene_selection_index = 0;
}
