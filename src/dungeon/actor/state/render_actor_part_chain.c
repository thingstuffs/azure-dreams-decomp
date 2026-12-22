#include "common.h"
#include "dungeon/actor/state.h"
#include "shared/object_node.h"

extern void render_actor_sprite_parts(void *unused, void *position, SpriteFrameState *sprite, s16 depth_bias);

/* Draw callback: draws the sprite parts of every unflagged sprite on this callback's registration chain,
 * starting at the body the dispatcher passes and following each node header's chain_next. */
s32 render_actor_part_chain(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    ActorRecord *state = body;
    ObjectNodeHeader *node;

    for (;;) {
        if (!(sprite->flags & SPRITE_HIDDEN)) {
            render_actor_sprite_parts(state, position, sprite, sprite->depth_bias);
        }
        node = NODE_HEADER(state)->chain_next;
        if (node == 0) {
            break;
        }
        state = NODE_BODY(node);
        position = node->position;
        sprite = node->sprite;
    }
    return 0;
}
