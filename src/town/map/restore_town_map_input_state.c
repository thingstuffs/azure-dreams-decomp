#include "town/map/body.h"
#include "common.h"
#include "town/map.h"

#include "town/map/state_data.h"
#include "dungeon/level/townmap.h"

/* Select and store an address based on the global byte value. */
void restore_town_map_input_state(TownMapBody *body) {
    TownMapUpdate handler;
    u32 status = town_map_status;

    if (status == 0xFF) {
        handler = advance_town_map_countdown_callback;
    } else if (status == 0) {
        handler = handle_town_map_input;
    } else {
        return;
    }
    body->update = handler;
}
