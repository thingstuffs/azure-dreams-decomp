/* Draw lines from the origin to an orbiting point and to the two meshes offset along X. */
#include "town/player/effect/orbit_and_spinning_meshes.h"
#include "town/event.h"

/* Draw a line to the target, then queue the half-scale mesh rotated about Y and the full-scale mesh rotated about X
 * there. */
void queue_half_and_full_scale_line_meshes(Fixed1616 target[3], ObjectPosition *position) {
    s32 half_scale;
    s32 full_scale;

    draw_random_colored_line(&position->x, target);

    half_scale = town_mesh_scale / 2;
    town_event_half_scale_mesh.scale.vx = half_scale;
    town_event_half_scale_mesh.scale.vy = half_scale;
    town_event_half_scale_mesh.scale.vz = half_scale;
    town_event_half_scale_mesh.rotation.vy = -town_motion_x_phase;
    queue_random_colored_mesh_lines(&town_event_half_scale_mesh, target);

    full_scale = town_mesh_scale;
    town_event_full_scale_mesh.scale.vx = full_scale;
    town_event_full_scale_mesh.scale.vy = full_scale;
    town_event_full_scale_mesh.scale.vz = full_scale;
    town_event_full_scale_mesh.rotation.vx = town_motion_y_phase;
    queue_random_colored_mesh_lines(&town_event_full_scale_mesh, target);
}

/* Adds the supplied offset to position X and returns the previously read rotation angle. */
static inline s32 add_x_and_get_angle(Fixed1616 position[3], s32 x_offset, Fixed1616 *rotation) {
    s32 angle = rotation->w.i;
    position[0].v += x_offset;
    return angle;
}

/* Update the orbit point from the angle and radius and draw a randomly colored line to the origin. Queue the
 * half-scale and full-scale line meshes using the offset point and origin. */
void update_orbit_and_draw_effects(ObjectPosition *origin) {
    s32 angle;

    town_motion_x_phase += town_motion_x_step;
    angle = town_motion_orbit_angle.w.i;
    town_motion_orbit_position[0].v = origin->x.v;
    town_motion_orbit_position[1].v = origin->y.v;
    town_motion_orbit_position[2].v = origin->z.v;
    town_motion_y_phase += town_motion_y_step;
    town_motion_orbit_position[1].v +=
        rcos(add_x_and_get_angle(town_motion_orbit_position, rsin(angle) * town_orbit_radius,
                                 &town_motion_orbit_angle)) *
        town_orbit_radius;
    draw_random_colored_line(town_motion_orbit_position, &origin->x);
    town_motion_offset_position[0].v = origin->x.v + town_orbit_radius * 0x1800;
    town_motion_offset_position[1].v = origin->y.v;
    town_motion_offset_position[2].v = origin->z.v;
    queue_half_and_full_scale_line_meshes(town_motion_offset_position, origin);
}
