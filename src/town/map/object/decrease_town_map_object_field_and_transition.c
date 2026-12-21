#include "common.h"
#include "shared/position_views.h"
#include "town/map/object.h"
#include "town/map.h"
#include "town/map/state_ids_data.h"
#include "dungeon/level/townmap.h"

extern void *town_map_state_values[];

/* Decrement the context's halfword at +0x0A, clamping it to zero and resetting the map state if it becomes negative. */
void lower_town_map_object_value_to_input(TownMapBody *body)
{
    void *next_update;

    body->context->rotation_y = body->context->rotation_y - 0x100;
    if (body->context->rotation_y < 0) {
        body->context->rotation_y = 0;
        body->update = handle_town_map_input;
        body->timer = (s8)town_map_state_ids[body->type_id];
        next_update = town_map_state_values[body->type_id];
        body->timer = 0x16;
        body->next_update = next_update;
    }
}
