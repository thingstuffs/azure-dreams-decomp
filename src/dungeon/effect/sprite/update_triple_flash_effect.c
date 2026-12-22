#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "slus.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/flash_entries.h"


/* Update state counters and cycle the primitive color for up to three flagged updates. */
void update_triple_flash_effect(ChannelTintedFlashBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    body->owner->active_child_count++;
    body->ticks++;
    advance_sprite_animation_and_textures(sprite);

    if (sprite->flags & SPRITE_ANIM_DONE) {
        body->flash_count++;
        if ((s16)body->flash_count >= 3) {
            NODE_HEADER(body)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }

        select_record_entry_and_value(sprite, flash_sprite_entries, 0);
        if (sprite->color.c.r != 0) {
            sprite->color.c.r = 0;
            sprite->color.c.g = 0x80;
            return;
        }
        if (sprite->color.c.g != 0) {
            sprite->color.c.g = 0;
            sprite->color.c.b = 0x80;
            return;
        }
        sprite->color.c.b = 0;
        sprite->color.c.r = 0x80;
    }
}
