#include "common.h"
#include "engine/graphics/sprite_scratch.h"

#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "dungeon/monster/kid.h"


/* Projects visible entries in the linked sprite chain using the current transition depth adjustment. */
s32 project_replacement_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position, SpriteFrameState *sprite, s32 unused)
{
    void *payload = initial_payload;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_entry;

    for (;;) {
        scratch->vertex_y_offset = kid_effect_depth_offset;

        if (!(sprite->flags & SPRITE_HIDDEN)) {
            project_sprite_commands(payload, position, sprite, sprite->depth_bias);
        }

        next_entry = NODE_HEADER(payload)->chain_next;
        if (next_entry == 0) {
            return 0;
        }
        payload = NODE_BODY(next_entry);
        position = next_entry->position;
        sprite = next_entry->sprite;
    }
}

/* The action reads signed halfwords from the actor and stores the scratch values as full words. */
