#include "shared/entity.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/graphics.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/state.h"

/* Walk linked entries, set the vertex y offset, and project entries with bit 0x80 clear. */
s32 render_actor_sprite_chain(StatusLinkedRenderBody *initial_state, ObjectPosition *position, SpriteFrameState *sprite)
{
    StatusLinkedRenderBody *state = initial_state;
    ObjectNodeHeader *next;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;

    for (;;) {
        scratch->vertex_y_offset = state->initial_state;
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
