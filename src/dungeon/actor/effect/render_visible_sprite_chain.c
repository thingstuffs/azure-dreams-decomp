#include "common.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/effect.h"
#include "shared/object_node.h"

/* Follow chain_next from the supplied body. Call draw_actor_sprite_parts for each sprite
 * with SPRITE_HIDDEN clear. */
s32 draw_visible_sprite_chain(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *chain_body = body;
    ObjectNodeHeader *node;

    for (;;) {
        if (!(sprite->flags & SPRITE_HIDDEN)) {
            draw_actor_sprite_parts(chain_body, position, sprite, sprite->depth_bias);
        }
        node = NODE_HEADER(chain_body)->chain_next;
        if (node == NULL) {
            break;
        }
        chain_body = NODE_BODY(node);
        position = node->position;
        sprite = node->sprite;
    }
    return 0;
}
