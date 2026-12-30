#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"
#include "dungeon/monster/sprite_callbacks.h"

/* Removes the sprite's node once its animation has finished, advancing the animation each update. */
void update_sprite_removing_when_flagged(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
    advance_sprite_animation_and_textures(sprite);
}
