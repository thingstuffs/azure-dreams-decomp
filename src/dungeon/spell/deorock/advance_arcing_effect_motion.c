#include "dungeon/spell/deorock/advance_arcing_effect_motion.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/motion.h"

/* Advances a rotating sprite along its velocity with a sinusoidal height offset and removes it after
   its duration. */
void update_arcing_effect_motion(TransformArcSpriteBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 x_pos;
    s32 x_step;
    s32 y_pos;
    s32 y_step;

    body->owner->active++;
    x_pos = position->x.v;
    x_step = position->velocity_x.v;
    y_pos = position->y.v;
    y_step = position->velocity_y.v;
    position->x.v = x_pos + x_step;
    position->y.v = y_pos + y_step;
    body->base_z += position->velocity_z.v;
    position->z.v = body->base_z -
                    ((rsin((0x800 / body->duration) * body->elapsed) >> 4) * 0xC000);
    sprite->angle_z += 0x300;
    body->elapsed++;
    if (body->duration < body->elapsed) {
        NODE_MARK_REMOVE(body);
    }
}
