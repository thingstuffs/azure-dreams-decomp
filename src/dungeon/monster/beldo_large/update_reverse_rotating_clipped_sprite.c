#include "shared/vector.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/screen.h"

#include "dungeon/effect/particle/display_copy_records.h"
#include "shared/direction.h"

/* Turns a sprite backwards each update, draws it in a fixed clip rectangle and removes it when its time is up. */
void update_reverse_rotating_clipped_sprite(RotatingClippedSpriteBody *effect, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite) {
    Rect rect = { 896, 320, 64, 64 };
    SignedPair16 center;
    u16 angle;
    u16 next_angle;
    s32 angle_sign;

    center.x = rect.x + (rect.w >> 1);
    center.y = rect.y + (rect.h >> 1);

    angle = sprite->angle_z;
    next_angle = angle - 0x28;
    angle_sign = next_angle << 16;
    angle = next_angle;
    if (angle_sign <= 0) {
        angle += ANGLE_FULL_TURN;
    }
    sprite->angle_z = angle;

    draw_transformed_sprite_with_clip_rect(effect, &rect, &center, CLIP_CLEAR_BACKGROUND, CLIP_SET_PRIORITY);

    effect->ticks_remaining--;
    if (effect->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
