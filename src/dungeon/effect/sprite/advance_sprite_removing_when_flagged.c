#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"
#include "dungeon/monster/sprite_callbacks.h"

/* Removes the sprite's node once its animation has finished, advancing the animation each update. */
void advance_sprite_removing_when_flagged(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        u16 *record_flags = &NODE_HEADER(body)->flags;
        *record_flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    advance_sprite_animation_and_textures(sprite);
}
