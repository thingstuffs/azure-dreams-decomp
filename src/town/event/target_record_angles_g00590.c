/* Applies paired target records and computes angle-based positions from a shared origin. */
/* inferred-strong target_record_angles_g00590; joins CL:town/func_800AC708,CL:town/func_800AC9AC,PD:town/engine:80100D18,PD:town/engine:80100D40,PD:town/engine:80100D42; no crossing cuts. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AC708, CL:town/func_800AC9AC, PD:town/engine:80100D18, PD:town/engine:80100D40, PD:town/engine:80100D42. */
#include "town/event/target_record_angles_g00590.h"
#include "town/event.h"

/* Initialize and apply the two town records to the target. */
void queue_two_mesh_quad_sets(Fixed1616 target[3], ObjectPosition *setup_data)
{
    s32 record_value;
    s32 record_value2;

    draw_random_colored_line((s32)setup_data, target);

    record_value = (s16)town_mesh_scale / 2;
    town_event_half_scale_mesh.field10 = record_value;
    town_event_half_scale_mesh.field14 = record_value;
    town_event_half_scale_mesh.field18 = record_value;
    town_event_half_scale_mesh.fieldA = -town_motion_x_phase;
    transform_and_queue_mesh_quads(&town_event_half_scale_mesh, target);

    record_value2 = (s16)town_mesh_scale;
    town_event_full_scale_mesh.field10 = record_value2;
    town_event_full_scale_mesh.field14 = record_value2;
    town_event_full_scale_mesh.field18 = record_value2;
    town_event_full_scale_mesh.field8 = town_motion_y_phase;
    transform_and_queue_mesh_quads(&town_event_full_scale_mesh, target);
}

/* Adds the supplied offset to position X and returns the previously read rotation angle. */
static inline s32 add_x_and_get_angle(IntVector3 *position, s32 x_offset, PositionRotationPair *rotation)
{
    s32 next_angle = rotation->angle;
    position->x += x_offset;
    return next_angle;
}

/* Update global positions using angle-based and fixed offsets from the origin. */
void update_positions_from_origin(ObjectPosition *origin)
{
    s32 angle;
    s32 scale;
    IntVector3 *position = &town_motion_orbit_position;
    s16 initial_angle;

    town_motion_x_phase += town_motion_x_step;
    {
        PositionRotationPair *rotation = &town_event_motion_pair;

        initial_angle = rotation->angle;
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
}
