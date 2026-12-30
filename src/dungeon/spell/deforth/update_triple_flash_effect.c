#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/flash_entries.h"

/* Restarts the flash in the next of red, green and blue each time its animation ends; removes it after the third. */
void update_triple_flash_effect(ChannelTintedFlashBody *body, ObjectPosition *unused_position,
                                SpriteFrameState *sprite) {
    body->owner->child_updates++;
    body->ticks++;
    advance_sprite_animation_and_textures(sprite);

    if (sprite->flags & SPRITE_ANIM_DONE) {
        body->flash_count++;
        if (body->flash_count >= 3) {
            NODE_MARK_REMOVE(body);
            return;
        }

        select_record_entry_and_value(sprite, flash_sprite_entries, 0);
        if (sprite->color.c.r != 0) {
            sprite->color.c.r = 0;
            sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
            return;
        }
        if (sprite->color.c.g != 0) {
            sprite->color.c.g = 0;
            sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            return;
        }
        sprite->color.c.b = 0;
        sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
    }
}
