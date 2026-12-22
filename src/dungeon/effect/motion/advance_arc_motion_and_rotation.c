#include "dungeon/effect/motion/advance_arc_motion_and_rotation.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/motion.h"


/* Advances a rotating sprite along its velocity with a sinusoidal height offset and removes it after
   its duration. */
void advance_arcing_effect_motion(TransformArcSpriteBody *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 x_pos;
    s32 x_step;
    s32 y_pos;
    s32 y_step;

    body->owner->active++;
    x_pos = motion->x.v;
    x_step = motion->velocity_x.v;
    y_pos = motion->y.v;
    y_step = motion->velocity_y.v;
    motion->x.v = x_pos + x_step;
    motion->y.v = y_pos + y_step;
    body->base_z += motion->velocity_z.v;
    motion->z.v = body->base_z -
        ((rsin((0x800 / body->duration) * body->elapsed) >> 4) * 0xC000);
    sprite->angle_z += 0x300;
    body->elapsed++;
    if (body->duration < (s16)body->elapsed) {
        NODE_MARK_REMOVE(body);
    }
}
