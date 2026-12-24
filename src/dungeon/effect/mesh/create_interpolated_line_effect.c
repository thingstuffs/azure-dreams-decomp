#include "shared/object_node.h"
#include "common.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/level.h"


/* In this image 0x80025340 is create_particle_burst_effect. */
extern s32 queue_shaded_line_chain();

/* Creates an object with height-adjusted endpoints and movement increments for 12 steps. */
void create_interpolated_line_effect(PlacedEffectSpellBody *spell, ObjectPosition *start_pos, ObjectPosition *end_pos)
{
    ObjectNodeHeader *obj;
    InterpolatedLineBody *motion;
    s32 end_z;
    s32 start_z;
    s32 step_z;
    s32 step_y;
    s32 z_value;
    s16 height;

    obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != 0) {
        motion = NODE_BODY(obj);
        motion->spell = spell;
        obj->update_callback = update_timed_movement_sequence;
        motion->phase = 0;
        motion->elapsed_ticks = 0;
        motion->x1 = start_pos->x.v;
        motion->origin.x.v = motion->x1;
        motion->y1 = start_pos->y.v;
        motion->origin.y.v = motion->y1;
        height = get_surface_height_at_record(start_pos);
        if (height >= 0x201) {
            z_value = start_pos->z.v;
        } else {
            z_value = height << 16;
        }
        motion->z1 = z_value;
        motion->origin.z.v = z_value;
        motion->x0 = end_pos->x.v;
        motion->y0 = end_pos->y.v;
        height = get_surface_height_at_record(end_pos);
        if (height >= 0x201) {
            motion->z0 = start_pos->z.v;
        } else {
            motion->z0 = height << 16;
        }
        motion->step_x = (end_pos->x.v - start_pos->x.v) / 12;
        end_z = motion->z0;
        start_z = motion->z1;
        effect_position_source = &motion->origin;
        step_z = (end_z - start_z) / 12;
        step_y = (end_pos->y.v - start_pos->y.v) / 12;
        motion->step_z = step_z;
        motion->step_y = step_y;
        queue_shaded_line_chain(obj);
    }
}
