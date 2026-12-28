#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect/shade.h"
#include "slus.h"
#include "dungeon/effect/shade_callbacks_api.h"

// Plays the sprite's animation and marks the effect for removal when it is done; clears every other sprite flag.
void update_effect_until_animation_ends(void *dataAfterFlags, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 retainedFlags;

    advance_sprite_animation_and_textures(sprite);
    retainedFlags = sprite->flags & SPRITE_ANIM_DONE;
    sprite->flags = retainedFlags;
    if (retainedFlags != 0) {
        NODE_MARK_REMOVE(dataAfterFlags);
    }
}
