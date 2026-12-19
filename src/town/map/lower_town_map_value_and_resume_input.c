/* Recovered retail twin. */
#include "common.h"
#include "town/map.h"
#include "town/map/state.h"
#include "town/map/body.h"
#include "town/map/state_ids_data.h"
#include "dungeon/level/townmap.h"





extern void* town_map_state_values[];

/*
 * Subtracts 0x200 from the inner field at offset 8; once negative, clamps it to zero and restores
 * the callback and indexed state values.
 */
void lower_town_map_value_and_resume_input(TownMapBody *object) {
    object->context->rotation_x -= 0x200;
    if ((s16)object->context->rotation_x < 0) {
        object->context->rotation_x = 0;
        object->update = handle_town_map_input;
        object->timer = (s8)town_map_state_ids[object->type_id];
        object->next_update = town_map_state_values[object->type_id];
    }
}
