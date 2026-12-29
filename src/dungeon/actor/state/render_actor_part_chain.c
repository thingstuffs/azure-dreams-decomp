#include "common.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/effect.h"
#include "shared/object_node.h"

/* Draw callback: draws the sprite parts of every unflagged sprite on this callback's registration chain,
 * starting at the body the dispatcher passes and following each node header's chain_next. */
s32 render_visible_sprite_chain(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    ActorRecord *chain_body = body;
    ObjectNodeHeader *node;

    for (;;) {
        if (!(sprite->flags & SPRITE_HIDDEN)) {
            render_actor_sprite_parts(chain_body, position, sprite, sprite->depth_bias);
        }
        node = NODE_HEADER(chain_body)->chain_next;
        if (node == 0) {
            break;
        }
        chain_body = NODE_BODY(node);
        position = node->position;
        sprite = node->sprite;
    }
    return 0;
}
