#include "town/player/position_handlers.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"


   /* out in advance_coordinates_toward_target */

#include "town/player/object/entity_record_fields.h"
#include "town/player.h"
#include "town/player/object.h"

/* Advance the fixed-point coordinates toward their targets and finish when the countdown expires. */
void advance_coordinates_toward_target(TownPlayerRecord *state, ObjectPosition *position) {
    s32 remaining;
    s32 current_coord;
    s32 current_coord_2;
    u16 steps_left;
    s32 target_y;

    steps_left = state->timer - 1;
    state->timer = steps_left;
    if ((s16) steps_left > 0) {
        current_coord_2 = position->x.v;
        position->x.v = (s32) (current_coord_2 + ((s32) ((state->target_x << 0x10)
            - current_coord_2) / (s16) steps_left));
        target_y = state->target_y;
        current_coord = position->y.v;
        remaining = ((s16)state->timer);
        position->y.v = (s32) (current_coord + ((s32) ((target_y << 0x10) - current_coord) / remaining));
        return;
    }
    position->x.v = (s32) (state->target_x << 0x10);
    position->y.v = (s32) (state->target_y << 0x10);
    clear_object_velocity((position));
    state->sub_callback = &update_falling_actor_and_handle_ground;
}
