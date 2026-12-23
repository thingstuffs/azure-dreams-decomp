#include "engine/graphics/select_sprite_entry_api.h"

struct ObjectPosition;
#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect.h"
#include "sdk/libgte.h"
#include "shared/object_node.h"
#include "dungeon/monster/cyclone/bobbing_motion.h"
#include "dungeon/monster/cyclone.h"
#include "dungeon/effect/camera_follow.h"


/* Advances motion and output animation, then signals completion after a short delay. */
void advance_cyclone_bobbing_effect(CycloneBobbingMotionBody *motion, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 frame_count;
    ObjectNodeHeader *object;

    frame_count = ++motion->count;
    switch (motion->state) {
    case 0:
        sprite->scale_y += 0x40;
        sprite->scale_x = sprite->scale_y;
        motion->path.x.v = motion->path.x.v + motion->path.velocity_x.v;
        position->x.v = motion->path.x.v;
        motion->path.y.v = motion->path.y.v + motion->path.velocity_y.v;
        position->y.v = motion->path.y.v;
        motion->path.z.v = motion->path.z.v + motion->path.velocity_z.v;
        position->z.v = motion->path.z.v - ((rsin(motion->count << 6) >> 4) * 0xC000);
        if (motion->count >= 0x20) {
            motion->count = 0;
            motion->state++;
        }
        break;
    case 1:
        if (frame_count < 4) {
            break;
        }
        NODE_MARK_REMOVE(motion);
        return;
    }
    object = NODE_HEADER(motion);
    select_nearby_target_and_initialize_slot(object, position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_sprite_entry(sprite, 0x47, 0);
    }

}
