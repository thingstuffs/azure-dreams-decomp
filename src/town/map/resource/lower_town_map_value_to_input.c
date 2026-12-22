#include "common.h"
#include "town/map.h"
#include "town/map/state_ids_data.h"
#include "dungeon/level/townmap.h"


/* Resume input and reset the countdown if the decrease takes the value below zero. */
void lower_town_map_value_to_input(TownMapBody *body) {
    body->context->rotation_y -= 0x200;
    if ((s16)body->context->rotation_y < 0) {
        body->context->rotation_y = 0;
        body->update = handle_town_map_input;
        body->timer = town_map_state_ids[body->type_id];
        body->next_update = town_map_state_values[body->type_id];
    }
}
