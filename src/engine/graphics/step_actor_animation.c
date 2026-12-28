#include "common.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "engine/sprite.h"

/* The step uses the flags in SpriteFrameState, also used by select_sprite_entry_with_flag. */

/* Advances the sprite's animation; after a step, or when an upload flag is set, handles its texture uploads for the
 * given slot. */
void step_actor_animation(SpriteFrameState *sprite, s32 slot_index)
{
    advance_sprite_frame_sequence(sprite);
    if (sprite->flags & (SPRITE_ANIM_STEPPED | SPRITE_UPLOAD_ALWAYS | SPRITE_UPLOAD_ONCE)) {
        register_sprite_slot(sprite, slot_index);
        sprite->flags &= ~SPRITE_UPLOAD_ONCE;
    }
}
