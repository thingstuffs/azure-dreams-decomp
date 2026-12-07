#include "shared/object_node.h"
#include "common.h"
#include "dungeon/effect/mesh.h"

typedef struct ObjSub {
    s32 arg;
    s32 x0;
    s32 y0;
    s32 z0;
    u8 pad10[0xC];
    s32 x1;
    s32 y1;
    s32 z1;
    u8 pad28[0xC];
    MeshEffectOrigin origin;
    s32 step_x;
    s32 step_y;
    s32 step_z;
    s16 phase;
    s16 elapsed_ticks;
} ObjSub;

extern s16 get_surface_height_at_record(void *);
extern s32 queue_shaded_line_chain(); /* Called with the node alone. */

/* Creates an object with height-adjusted endpoints and movement increments for 12 steps. */
void create_interpolated_line_effect(s32 object_arg, ObjectPosition *start_pos, ObjectPosition *end_pos)
{
    ObjectNodeHeader *obj;
    ObjSub *motion;
    s32 end_z;
    s32 start_z;
    s32 step_z;
    s32 step_y;
    s32 z_value;
    s16 height;

    obj = (ObjectNodeHeader *)allocate_flagged_object_node(0x212);
    if (obj != 0) {
        motion = NODE_BODY(obj);
        motion->arg = object_arg;
        obj->update_callback = D_80025940;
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
