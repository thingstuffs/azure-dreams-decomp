#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/vector.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"

/* Adjust the position, update the object, and propagate its status to the node and global flags. */
void lower_sprite_until_animation_finishes(void *body, ObjectPosition *position, SpriteFrameState *object) {
    position->z.v += 0xFFFE8000;
    advance_sprite_animation_and_textures(object);
    if (object->flags & 0x6000) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
