#include "shared/entity.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/graphics.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/state.h"

/* Draw each sprite of a linked effect chain that is not hidden, with that entry's vertex y offset. */
s32 render_status_linked_sprite_chain(StatusLinkedRenderBody *initial_state, ObjectPosition *position, SpriteFrameState *sprite)
{
    StatusLinkedRenderBody *state = initial_state;
    ObjectNodeHeader *next;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;

    for (;;) {
        scratch->vertex_y_offset = state->vertex_y_offset;
        if (!(sprite->flags & SPRITE_HIDDEN)) {
            project_sprite_commands(state, position, sprite, sprite->depth_bias);
        }

        next = NODE_HEADER(state)->chain_next;
        if (next != 0) {
            state = NODE_BODY(next);
            position = next->position;
            sprite = next->sprite;
            continue;
        }
        return 0;
    }
}
