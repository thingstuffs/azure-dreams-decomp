#include "shared/object_flags.h"
#include "sdk/abs.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/beldo_large/timed_offset_motion.h"

/* Advances motion and byte state, flagging completion near the target or when the timer expires. */
void update_beldo_large_particle(TimedOffsetMotionBody *obj, ObjectPosition *position, SpriteFrameState *sprite) {
    position->x.v += obj->velocity_x;
    position->y.v += obj->velocity_y;
    position->z.v += obj->velocity_z;

    obj->velocity_x += obj->acceleration_x;
    obj->velocity_y += obj->acceleration_y;
    obj->velocity_z += obj->acceleration_z;

    if (abs(obj->target_x - position->x.w.i) < 16 &&
        abs(obj->target_y - position->y.w.i) < 16 &&
        abs(obj->target_z - position->z.w.i) < 16) {
        NODE_MARK_REMOVE(obj);
    }

    if (sprite->color.c.r < COLOR_NEUTRAL_LEVEL) {
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = sprite->color.c.b + 8;
    }

    if ((obj->lifetime_eighths -= 8) <= 0) {
        NODE_MARK_REMOVE(obj);
    }
}
