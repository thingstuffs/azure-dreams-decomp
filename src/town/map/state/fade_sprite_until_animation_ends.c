#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "town/map/state.h"
#include "shared/object_node.h"

/* Animates the sprite while darkening it each call, and marks the object for removal once the animation is done. */
void fade_sprite_until_animation_ends(void *flags_end, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    advance_sprite_animation_and_textures(sprite);
    sprite->color.word += 0xFFEFEFF0;
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(flags_end);
    }
}
