#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "slus.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite/sentinel_sprite_body.h"
#include "dungeon/effect/sprite.h"

/* Sets the node's removal flag and the pending-removal flag when the body's removal sentinel is 0xFF, then advances
 * the sprite's animation and textures. */
void advance_sprite_removing_on_sentinel(SentinelSpriteEffectBody *body, ObjectPosition *unused, SpriteFrameState *sprite)
{
    if (body->removal_sentinel == 0xFF) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    advance_sprite_animation_and_textures(sprite);
}
