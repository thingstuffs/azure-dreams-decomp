#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "dungeon/effect/sprite.h"


/* Raises the spiral controller's active count, grows the sprite and removes the node when its animation ends. */
void update_growing_sprite_effect(GrowingSparkBody *spark, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    spark->owner->active++;
    sprite->scale_x = sprite->scale_y = (sprite->scale_y + 0x800);
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_HEADER(spark)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
