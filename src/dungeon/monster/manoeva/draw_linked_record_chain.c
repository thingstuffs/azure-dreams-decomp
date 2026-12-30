#include "common.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/monster/manoeva.h"

#include "engine/graphics.h"

/* Draws the sprite of every node in the chain, with the shared vertical vertex offset cleared. */
s32 draw_linked_record_chain(OffsetMotionObjectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    SPRITE_SCRATCH->vertex_y_offset = 0;
    for (;;) {
        ObjectNodeHeader *next;

        project_sprite_commands(body, position, sprite, -16);
        next = NODE_HEADER(body)->chain_next;
        if (next == NULL) {
            return 0;
        }
        body = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    }
}

