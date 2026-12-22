#include "common.h"
#include "town/map.h"
#include "town/map/state.h"
#include "town/map/body.h"
#include "town/map/state_ids_data.h"
#include "dungeon/level/townmap.h"






/*
 * Subtracts 0x200 from the inner field at offset 8; once negative, clamps it to zero and restores
 * the callback and indexed state values.
 */
void lower_town_map_value_and_resume_input(TownMapBody *body) {
    body->context->rotation_x -= 0x200;
    if ((s16)body->context->rotation_x < 0) {
        body->context->rotation_x = 0;
        body->update = handle_town_map_input;
        body->timer = town_map_state_ids[body->type_id];
        body->next_update = town_map_state_values[body->type_id];
    }
}
