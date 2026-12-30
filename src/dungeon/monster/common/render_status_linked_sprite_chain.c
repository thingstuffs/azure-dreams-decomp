#include "shared/entity.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/graphics.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/state.h"

/* Draw each sprite of a linked effect chain that is not hidden, with that entry's vertex y offset. */
s32 draw_status_linked_sprite_chain(StatusLinkedRenderBody *first_body, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
    StatusLinkedRenderBody *body = first_body;
    ObjectNodeHeader *next;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;

    for (;;) {
        scratch->vertex_y_offset = body->vertex_y_offset;
        if (!(sprite->flags & SPRITE_HIDDEN)) {
            project_sprite_commands(body, position, sprite, sprite->depth_bias);
        }

        next = NODE_HEADER(body)->chain_next;
        if (next != NULL) {
            body = NODE_BODY(next);
            position = next->position;
            sprite = next->sprite;
            continue;
        }
        return 0;
    }
}
