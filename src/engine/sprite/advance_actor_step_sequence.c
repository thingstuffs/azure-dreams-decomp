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
    void *node;
    AnimationFrameEntry *step;

    old_flags = sprite->flags;
    flags = old_flags & 0xCFFF;
    if (!(old_flags & 0x800)) {
        u8 ticks_left = sprite->frame_ticks - 1;
        sprite->frame_ticks = ticks_left;
        if ((s8)ticks_left <= 0) {
            node = sprite->frame_entry;
            if (((AnimationFrameEntry *)node)->kind != 0) {
                s16 step_type;
                node = (u8 *)node + 8;
                step = (AnimationFrameEntry *)node;
                step_type = step->kind;
                if (step_type == 0) {
                    flags |= 0x5000;
                } else {
                    if (step_type == 1) {
                        step = (AnimationFrameEntry *)step->source;
                        flags |= 0x2000;
                        sprite->frame_index = 0;
                    } else {
                        sprite->frame_index = sprite->frame_index + 1;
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
