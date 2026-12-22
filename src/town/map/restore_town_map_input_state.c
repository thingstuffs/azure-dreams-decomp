#include "town/map/body.h"
#include "common.h"
#include "town/map.h"

#include "town/map/state_data.h"
#include "dungeon/level/townmap.h"

/* Select and store an address based on the global byte value. */
void restore_town_map_input_state(TownMapBody *body) {
    u8 value = town_map_status;

    if (value == 0xFF) {
        body->update = advance_town_map_countdown_callback;
    } else if (value == 0) {
        body->update = handle_town_map_input;
    }
}
