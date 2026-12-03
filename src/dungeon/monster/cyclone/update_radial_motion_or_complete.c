#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/monster/cyclone.h"
#include "sdk/libgte.h"
#include "slus.h"

/* Updates radial position or sets completion flags based on the object state. */
void update_radial_motion_or_complete(RandomizedMotionObjectBody *motion, ObjectPosition *position, SpriteFrameState *object)
{
    s32 y_offset;
    union {
        RandomizedMotionObjectBody *body;
        u16 *words;
    } body_view;

    body_view.body = motion;
    motion->update_count++;
    advance_sprite_animation_and_textures(object);
    if (object->flags & 0x6000) {
        body_view.words[-1] |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    motion->radius += motion->radius_growth;
    position->x.v = position->velocity_x.v + (((rcos(motion->phase) >> 4) *
                           (s16)motion->radius) << 8);
    y_offset = (rsin(motion->phase) >> 4) * (s16)motion->radius;
    position->z.w.i -= 2;
    position->y.v = position->velocity_y.v + (y_offset << 8);
}
