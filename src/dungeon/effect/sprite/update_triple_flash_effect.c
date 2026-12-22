#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "slus.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/flash_entries.h"


/* Update state counters and cycle the primitive color for up to three flagged updates. */
void update_triple_flash_effect(ChannelTintedFlashBody *state, ObjectPosition *unused, SpriteFrameState *primitive)
{
    FacingTravelSpell *owner;
    u16 cycle_count;

    owner = state->owner;
    owner->active_child_count++;
    state->ticks++;
    advance_sprite_animation_and_textures(primitive);

    if (primitive->flags & SPRITE_ANIM_DONE) {
        cycle_count = state->flash_count + 1;
        state->flash_count = cycle_count;
        if ((s16)cycle_count >= 3) {
            NODE_HEADER(state)->flags |= NODE_REMOVE;
            object_flag_block.flags = (u32)(object_flag_block.flags | OBJECT_REMOVE_PENDING);
            return;
        }

        select_record_entry_and_value(primitive, flash_sprite_entries, 0);
        if (primitive->color.c.r != 0) {
            primitive->color.c.r = 0;
            primitive->color.c.g = 0x80;
            return;
        }
        if (primitive->color.c.g != 0) {
            primitive->color.c.g = 0;
            primitive->color.c.b = 0x80;
            return;
        }
        primitive->color.c.b = 0;
        primitive->color.c.r = 0x80;
    }
}
