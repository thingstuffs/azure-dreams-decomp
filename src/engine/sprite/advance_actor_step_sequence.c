#include "common.h"

#include "engine/sprite.h"
#include "shared/animation_views.h"
#include "shared/sprite_frame_state.h"
#include "slus/animation_tick_data.h"

/* Advances the sprite's timed frame sequence and updates its state flags. */
void advance_actor_step_sequence(SpriteFrameState *sprite)
{
    u16 old_flags;
    s32 flags;
    AnimationFrameEntry *node;
    AnimationFrameEntry *step;

    old_flags = sprite->flags;
    flags = old_flags & (~(SPRITE_ANIM_STEPPED | SPRITE_ANIM_LOOPED));
    if (!(old_flags & SPRITE_ANIM_PAUSED)) {
        u8 ticks_left = --sprite->frame_ticks;
        if ((s8)ticks_left <= 0) {
            node = sprite->frame_entry;
            if (node->kind != 0) {
                s16 step_type;
                step = node + 1;
                step_type = step->kind;
                if (step_type == 0) {
                    flags |= 0x5000;
                } else {
                    if (step_type == 1) {
                        /* A kind 1 entry points at the entry to continue with. */
                        step = (AnimationFrameEntry *)step->source;
                        flags |= 0x2000;
                        sprite->frame_index = 0;
                    } else {
                        sprite->frame_index++;
                    }
                    sprite->frame_ticks = step->value / animation_tick_scale;
                    flags |= 0x1000;
                    sprite->source = step->source;
                }
                sprite->frame_entry = step;
            }
        }
    }
    sprite->flags = flags;
}
