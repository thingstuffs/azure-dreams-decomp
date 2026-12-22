#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town.h"
#include "town/player/position.h"
#include "town/player/state.h"
#include "town/data.h"

#include "town/player/call_the_handler_selects_nonzero_entry_g01123.h"

/* Updates countdown-driven motion and invokes callbacks at selected ticks. */
void update_actor_action_state(TownPlayerRecord *state, ObjectPosition *motion, struct SpriteFrameState *sprite) {
    s16 ticks_left;
    s32 target_position;

    resolve_collision_axis_order(motion);
    if (state->timer >= 15) {
        target_position = (s32)((u32)(state->move_target_z +
                   timed_actor_action_z_offsets[21 - state->timer]) << 16);
    } else {
        target_position = (s32)((u32)state->move_target_z << 16);
    }


    if (state->timer == 19)
        dispatch_selected_entry_if_nonzero(timed_scene_handler_entries, state, sprite);
    if (state->timer == 15)
        dispatch_selected_entry_if_nonzero(timed_action_15_handler_entries, state, sprite);
    if (state->timer == 12)
        dispatch_selected_entry_if_nonzero(timed_action_12_handler_entries, state, sprite);
    ticks_left = (u16)state->timer - 1;
    state->timer = ticks_left;
    if ((s32)((u32)(u16)ticks_left << 16) <= 0) {
        motion->velocity_x.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_z.v = 0;
        init_height_interpolation_action(state, motion, sprite);
        return;
    }
    motion->velocity_z.v = target_position - motion->z.v;
}
