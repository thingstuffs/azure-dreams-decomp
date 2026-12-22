#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect/shade.h"
#include "slus.h"
#include "dungeon/effect/shade_callbacks_api.h"

// Updates the object, retains its 0x6000 flags, and marks the preceding and global flags if any remain.
void update_effect_until_animation_ends(void *dataAfterFlags, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 retainedFlags;

    advance_sprite_animation_and_textures(sprite);
    retainedFlags = sprite->flags & SPRITE_ANIM_DONE;
    sprite->flags = retainedFlags;
    if (retainedFlags != 0) {
        NODE_HEADER(dataAfterFlags)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
