#include "dungeon/monster/cyclone.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/graphics.h"
#include "slus.h"

/*
 * Animates an eight-step effect, moves it during the first five steps, switches palette rows, and
 * removes it at step eight.
 */
void advance_cyclone_frame_effect(DirectionalClutEffectBody *anim_state, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 step_bits;
    s32 frame;
    s32 rounded_frame;

    step_bits = anim_state->step + 1;
    anim_state->step = step_bits;
    step_bits = step_bits << 16;
    frame = step_bits >> 16;
    if (frame >= 8) {
        NODE_HEADER(anim_state)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    if (frame >= 6) {
        s32 frame_offset;
        frame_offset = frame + 6;
        frame = anim_state->direction_index + frame_offset;
        rounded_frame = frame;
        sprite->clut = anim_state->base_clut + (frame % 8) + 8;
    } else {
        s32 frame_offset;
        frame_offset = frame + 6;
        frame = anim_state->direction_index + frame_offset;
        rounded_frame = frame;
        sprite->clut = anim_state->base_clut + (frame % 8);
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
    }
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & 0x6000) {
        select_sprite_entry(sprite, 0x31, 0);
    }
}
