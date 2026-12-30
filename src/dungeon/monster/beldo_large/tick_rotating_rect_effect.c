#include "shared/vector.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/screen.h"

#include "dungeon/effect/particle/display_copy_records.h"

/* Rotate by 40 angle units per tick and redraw at the center of the 64-by-64 rectangle until expiry. */
void tick_rotating_rect_effect(RotatingClippedSpriteBody *effect, ObjectPosition *unused_position,
                               SpriteFrameState *sprite) {
    Rect rect = { 896, 256, 64, 64 };
    SignedPair16 center;

    center.x = rect.x + (rect.w >> 1);
    center.y = rect.y + (rect.h >> 1);
    sprite->angle_z += 0x28;
    draw_transformed_sprite_with_clip_rect(effect, &rect, &center, CLIP_CLEAR_BACKGROUND, CLIP_SET_PRIORITY);

    effect->ticks_remaining--;
    if (effect->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
