/* Applies paired target records and computes angle-based positions from a shared origin. */
#include "town/event/target_record_angles_g00590.h"
#include "town/event.h"

/* Initialize and apply the two town records to the target. */
void queue_two_mesh_quad_sets(Fixed1616 target[3], ObjectPosition *position)
{
    s32 half_scale;
    s32 full_scale;

    draw_random_colored_line((s32)position, target);

    half_scale = (s16)town_mesh_scale / 2;
    town_event_half_scale_mesh.field10 = half_scale;
    town_event_half_scale_mesh.field14 = half_scale;
    town_event_half_scale_mesh.field18 = half_scale;
    town_event_half_scale_mesh.fieldA = -town_motion_x_phase;
    transform_and_queue_mesh_quads(&town_event_half_scale_mesh, target);

    full_scale = (s16)town_mesh_scale;
    town_event_full_scale_mesh.field10 = full_scale;
    town_event_full_scale_mesh.field14 = full_scale;
    town_event_full_scale_mesh.field18 = full_scale;
    town_event_full_scale_mesh.field8 = town_motion_y_phase;
    transform_and_queue_mesh_quads(&town_event_full_scale_mesh, target);
}

/* Adds the supplied offset to position X and returns the previously read rotation angle. */
static inline s32 add_x_and_get_angle(IntVector3 *position, s32 x_offset, Fixed1616 *rotation)
{
    s32 next_angle = rotation->w.i;
    position->x += x_offset;
    return next_angle;
}

/* Update global positions using angle-based and fixed offsets from the origin. */
void update_positions_from_origin(ObjectPosition *origin)
{
    Fixed1616 *rotation;
    s32 angle;
    s32 scale;
    IntVector3 *position = &town_motion_orbit_position;
    s16 initial_angle;

    town_motion_x_phase += town_motion_x_step;
    rotation = &town_event_motion_pair;

    initial_angle = rotation->w.i;
    angle = initial_angle;
    position->x = origin->x.v;
    position->y = origin->y.v;
    position->z = origin->z.v;
    town_motion_y_phase += town_motion_y_step;
    position->y += rcos(add_x_and_get_angle(
        position, rsin(angle) * town_orbit_radius, rotation)) * town_orbit_radius;
    draw_random_colored_line((s32)position, (origin));
    scale = town_orbit_radius;
    town_motion_offset_position[0].v = origin->x.v + scale * 0x1800;
    town_motion_offset_position[1].v = origin->y.v;
    town_motion_offset_position[2].v = origin->z.v;
    queue_two_mesh_quad_sets(town_motion_offset_position, (origin));
}
