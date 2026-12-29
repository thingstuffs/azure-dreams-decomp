#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/monster/cyclone.h"
#include "engine/graphics.h"
#include "slus.h"

/* Advances the animation, moves its sprite, and marks completion after eight ticks. */
void advance_eight_tick_animation(DirectionalClutEffectBody *anim, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 frame_bits;
    s32 tick;
    s32 clut_index;
    s32 clut_index_copy;

    frame_bits = anim->step + 1;
    anim->step = frame_bits;
    frame_bits = frame_bits << 16;
    tick = frame_bits >> 16;
    if (tick >= 8) {
        NODE_MARK_REMOVE(anim);
        return;
    }
    if (tick >= 6) {
        s32 frame_offset;
        frame_offset = tick + 6;
        clut_index = anim->direction_index + frame_offset;
        clut_index_copy = clut_index;
        sprite->clut = anim->base_clut + (clut_index % 8) + 8;
    } else {
        s32 frame_offset;
        frame_offset = tick + 6;
        clut_index = anim->direction_index + frame_offset;
        clut_index_copy = clut_index;
        sprite->clut = anim->base_clut + (clut_index % 8);
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
    }
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_sprite_entry(sprite, 0x30, 0);
    }
}
