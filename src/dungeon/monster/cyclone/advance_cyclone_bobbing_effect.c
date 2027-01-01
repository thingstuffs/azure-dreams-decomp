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

/* Grow the sprite and bob it along its path for 32 ticks, then mark it for removal four ticks later. */
void update_cyclone_bobbing_effect(CycloneBobbingMotionBody *motion, ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    s16 frame_count;
    ObjectNodeHeader *object;

    frame_count = ++motion->ticks;
    switch (motion->state) {
    case CYCLONE_TRAVEL:
        sprite->scale_y += 0x40;
        sprite->scale_x = sprite->scale_y;
        motion->path.x.v += motion->path.velocity_x.v;
        position->x.v = motion->path.x.v;
        motion->path.y.v += motion->path.velocity_y.v;
        position->y.v = motion->path.y.v;
        motion->path.z.v += motion->path.velocity_z.v;
        position->z.v = motion->path.z.v - ((rsin(motion->ticks << 6) >> 4) * 0xC000);
        if (motion->ticks >= 32) {
            motion->ticks = 0;
            motion->state++;
        }
        break;
    case CYCLONE_LINGER:
        if (frame_count < 4) {
            break;
        }
        NODE_MARK_REMOVE(motion);
        return;
    }
    object = NODE_HEADER(motion);
    start_camera_tracking_if_near(object, position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_sprite_entry(sprite, 0x47, 0);
    }
}
