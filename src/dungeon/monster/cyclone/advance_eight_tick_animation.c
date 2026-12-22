#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/monster/cyclone.h"
#include "engine/graphics.h"
#include "slus.h"

/* Advances the animation, moves its sprite, and marks completion after eight ticks. */
void advance_eight_tick_animation(DirectionalClutEffectBody *anim, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 frame_bits;
    s32 frame_index;
    s32 div_index;

    frame_bits = anim->step + 1;
    anim->step = frame_bits;
    frame_bits = frame_bits << 16;
    frame_index = frame_bits >> 16;
    if (frame_index >= 8) {
        NODE_MARK_REMOVE(anim);
        return;
    }
    if (frame_index >= 6) {
        s32 frame_offset;
        frame_offset = frame_index + 6;
        frame_index = anim->direction_index + frame_offset;
        div_index = frame_index;
        sprite->clut = anim->base_clut + (frame_index % 8) + 8;
    } else {
        s32 frame_offset;
        frame_offset = frame_index + 6;
        frame_index = anim->direction_index + frame_offset;
        div_index = frame_index;
        sprite->clut = anim->base_clut + (frame_index % 8);
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
    }
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_sprite_entry(sprite, 0x30, 0);
    }
}
