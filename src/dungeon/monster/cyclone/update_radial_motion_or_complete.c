#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/monster/cyclone.h"
#include "sdk/libgte.h"
#include "slus.h"

/* Moves the effect sprite outward from its origin while it rises, and marks it for removal when its animation ends. */
void update_radial_motion_or_complete(RandomizedMotionObjectBody *motion, ObjectPosition *position,
                                      SpriteFrameState *sprite) {
    s32 y_offset;

    motion->update_count++;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(motion);
        return;
    }

    motion->radius += motion->radius_growth;
    position->x.v = position->velocity_x.v + (((rcos(motion->radial_angle) >> 4) * motion->radius) << 8);
    y_offset = (rsin(motion->radial_angle) >> 4) * motion->radius;
    position->z.w.i -= 2;
    position->y.v = position->velocity_y.v + (y_offset << 8);
}
