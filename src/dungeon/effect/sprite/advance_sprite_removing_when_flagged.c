#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"

/* Marks the record when target flags are set, then processes the target. */
void advance_sprite_removing_when_flagged(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        u16 *record_flags = &NODE_HEADER(body)->flags;
        *record_flags = (u16)(*record_flags | 0x8000);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    advance_sprite_animation_and_textures(sprite);
}
