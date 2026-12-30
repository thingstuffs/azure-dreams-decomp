#include "common.h"
#include "shared/object_node.h"
#include "dungeon/monster/troll.h"

/* Draw each motion line effect in the chain, passing a depth bias of zero. */
s32 draw_segmented_motion_line_chain(struct FlashLineBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *next;

    for (;;) {
        draw_segmented_motion_lines(body, position, sprite, 0);
        next = NODE_HEADER(body)->chain_next;
        if (next == NULL) {
            return 0;
        }
        body = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    }
}
