#include "common.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "engine/sprite.h"

/* The step uses the flags in SpriteFrameState, also used by select_sprite_entry_with_flag. */

/* Updates the entity, then dispatches and clears bit 0x20 if any flags in 0x1220 are set. */
void step_actor_animation(SpriteFrameState *sprite, s32 slot_index)
{
    advance_actor_step_sequence(sprite);
    if (sprite->flags & (SPRITE_ANIM_STEPPED | SPRITE_UPLOAD_ALWAYS | SPRITE_UPLOAD_ONCE)) {
        register_sprite_slot(sprite, slot_index);
        sprite->flags &= ~SPRITE_UPLOAD_ONCE;
    }
}
