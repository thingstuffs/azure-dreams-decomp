#include "common.h"
#include "town/person.h"
#include "town/person/motion.h"





/* Smooth coordinates toward the adjusted sample, snapping to it when the timer expires. */
void approach_person_sample(TownObjectRecord *state, ObjectPosition *coords) {
    Fixed1616 sampled_coords[6];
    s32 z_offset;
    u16 ticks_left;

    if (state->unk_90 < 100) {
        state->state_callback.as_pm = move_person_toward_sample;
    }
    load_position_history_entry(sampled_coords, 4);
    z_offset = get_map_cell_step_size(coords);
    sampled_coords[2].w.i -= z_offset + advance_person_sine_offset(state);
    ticks_left = state->timer - 1;
    state->timer = ticks_left;
    if ((s16)ticks_left < 0) {
        coords->velocity_x.w.i = coords->x.w.i = sampled_coords[0].w.i;
        coords->velocity_y.w.i = coords->y.w.i = sampled_coords[1].w.i;
        coords->velocity_z.w.i = coords->z.w.i = sampled_coords[2].w.i;
        state->state_callback.as_pm = update_person_coordinates;
        state->timer = 150;
        return;
    }
    coords->x.w.i = (coords->x.w.i + sampled_coords[0].w.i) / 2;
    coords->y.w.i = (coords->y.w.i + sampled_coords[1].w.i) / 2;
    coords->z.w.i = (coords->z.w.i + sampled_coords[2].w.i) / 2;
}
