#include "common.h"

#include "engine/sprite.h"
#include "shared/animation_views.h"
#include "shared/sprite_frame_state.h"
#include "slus/animation_tick_data.h"

/* Advances the sprite's timed frame sequence and updates its state flags. */
void advance_actor_step_sequence(SpriteFrameState *sprite)
{
    u16 old_flags = sprite->flags;
    s32 flags = old_flags & ~(SPRITE_ANIM_STEPPED | SPRITE_ANIM_LOOPED);

    if (!(old_flags & SPRITE_ANIM_PAUSED) && --sprite->frame_ticks <= 0) {
        AnimationFrameEntry *entry = sprite->frame_entry;
        AnimationFrameEntry *next;

        if (entry->kind != 0) {
            next = entry + 1;
            if (next->kind == 0) {
                flags |= SPRITE_ANIM_ENDED | SPRITE_ANIM_STEPPED;
            } else {
                if (next->kind == 1) {
                    /* A kind 1 entry points at the entry to continue with. */
                    next = (AnimationFrameEntry *)next->source.commands;
                    flags |= SPRITE_ANIM_LOOPED;
                    sprite->frame_index = 0;
                } else {
                    sprite->frame_index++;
                }
                sprite->frame_ticks = next->value / animation_tick_scale;
                flags |= SPRITE_ANIM_STEPPED;
                sprite->source = next->source.commands;
            }
            sprite->frame_entry = next;
        }
    }
    sprite->flags = flags;
}
