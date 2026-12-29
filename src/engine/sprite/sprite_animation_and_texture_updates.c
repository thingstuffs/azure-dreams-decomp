#include "common.h"

#include "engine/sprite.h"
#include "shared/animation_views.h"
#include "shared/sprite_frame_state.h"
#include "slus/animation_tick_data.h"
#include "engine/graphics.h"
#include "slus.h"

/* Advances the sprite's timed frame sequence and updates its state flags. */
void advance_sprite_frame_sequence(SpriteFrameState *sprite)
{
    u16 old_flags = sprite->flags;
    s32 flags = old_flags & ~(SPRITE_ANIM_STEPPED | SPRITE_ANIM_LOOPED);

    if (!(old_flags & SPRITE_ANIM_PAUSED) && --sprite->frame_ticks <= 0) {
        AnimationFrameEntry *entry = sprite->frame_entry;
        AnimationFrameEntry *next;

        if (entry->kind != ANIM_ENTRY_END) {
            next = entry + 1;
            if (next->kind == ANIM_ENTRY_END) {
                flags |= SPRITE_ANIM_ENDED | SPRITE_ANIM_STEPPED;
            } else {
                if (next->kind == ANIM_ENTRY_JUMP) {
                    /* A kind 1 entry points at the entry to continue with. */
                    next = next->source.jump;
                    flags |= SPRITE_ANIM_LOOPED;
                    sprite->frame_index = 0;
                } else {
                    sprite->frame_index++;
                }
                sprite->frame_ticks = next->duration / animation_tick_scale;
                flags |= SPRITE_ANIM_STEPPED;
                sprite->source = next->source.commands;
            }
            sprite->frame_entry = next;
        }
    }
    sprite->flags = flags;
}

/* Runs both update steps on a sprite. */
void advance_sprite_animation_and_textures(SpriteFrameState *sprite)
{
    advance_sprite_frame_sequence(sprite);
    upload_entry_textures(sprite);
}
