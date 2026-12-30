#include "dungeon/effect/mesh_callbacks_api.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect.h"
#include "dungeon/item/effect.h"

/* Queues the mesh of every object in a linked chain for drawing, using each sprite's depth bias. Returns 0. */
s32 draw_linked_mesh_chain(OrbitingTeleportEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *next;
    do {
        transform_mesh_and_append_draw_packets(body, position, sprite, sprite->depth_bias);
        next = NODE_HEADER(body)->chain_next;
        body = NODE_BODY(next);
        if (next != NULL) {
            position = next->position;
            sprite = next->sprite;
        }
    } while (next != NULL);
    return 0;
}
