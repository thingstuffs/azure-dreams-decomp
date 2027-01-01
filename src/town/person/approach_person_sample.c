#include "common.h"
#include "town/person.h"
#include "town/person/motion.h"

/* Smooth coordinates toward the adjusted sample, snapping to it when the timer expires. */
void approach_person_sample(TownObjectRecord *object, ObjectPosition *coords) {
    Fixed1616 sampled_coords[6];
    s32 z_offset;

    if (object->work_90 < 100) {
        object->state_callback = move_person_toward_sample;
    }
    load_position_history_entry(sampled_coords, FOLLOWER_FOUR_PUSHES_BACK);
    z_offset = get_map_cell_height_offset(coords);
    sampled_coords[2].w.i -= z_offset + advance_person_sine_offset(object);
    object->timer--;
    if (object->timer < 0) {
        coords->velocity_x.w.i = coords->x.w.i = sampled_coords[0].w.i;
        coords->velocity_y.w.i = coords->y.w.i = sampled_coords[1].w.i;
        coords->velocity_z.w.i = coords->z.w.i = sampled_coords[2].w.i;
        object->state_callback = hover_kewne_follower_in_place;
        object->timer = 150;
        return;
    }
    coords->x.w.i = (coords->x.w.i + sampled_coords[0].w.i) / 2;
    coords->y.w.i = (coords->y.w.i + sampled_coords[1].w.i) / 2;
    coords->z.w.i = (coords->z.w.i + sampled_coords[2].w.i) / 2;
}
