#include "dungeon/monster/cyclone.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/graphics.h"
#include "slus.h"

/*
 * Animates an eight-step effect: moves it during the first five steps, switches to other palettes for the next two,
 * and removes it at step eight.
 */
void update_cyclone_frame_effect(DirectionalClutEffectBody *anim_state, ObjectPosition *position,
                                 SpriteFrameState *sprite) {
    s32 step_bits;
    s32 tick;
    s32 clut_index;
    s32 clut_index_copy;

    step_bits = anim_state->step + 1;
    anim_state->step = step_bits;
    step_bits <<= 16;
    tick = step_bits >> 16;
    if (tick >= 8) {
        NODE_MARK_REMOVE(anim_state);
        return;
    }
    if (tick >= 6) {
        s32 frame_offset;
        frame_offset = tick + 6;
        clut_index = anim_state->direction_index + frame_offset;
        clut_index_copy = clut_index;
        sprite->clut = anim_state->base_clut + (clut_index % 8) + 8;
    } else {
        s32 frame_offset;
        frame_offset = tick + 6;
        clut_index = anim_state->direction_index + frame_offset;
        clut_index_copy = clut_index;
        sprite->clut = anim_state->base_clut + (clut_index % 8);
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
    }
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_sprite_entry(sprite, 0x31, 0);
    }
}
