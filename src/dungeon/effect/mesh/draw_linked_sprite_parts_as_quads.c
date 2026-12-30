
struct SpriteFrameState;

struct ObjectPosition;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh.h"

/* Transforms and draws sprite parts as quads for every linked node using each sprite's depth offset. */
s32 draw_linked_sprite_parts_as_quads(struct CentralChildEffectState *payload, ObjectPosition *position,
                                      SpriteFrameState *sprite) {
    ObjectNodeHeader *next;
    do {
        transform_sprite_parts_to_quads(payload, position, sprite, sprite->depth_bias);
        next = NODE_HEADER(payload)->chain_next;
        if (next == NULL) break;
        payload = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    } while (1);
    return 0;
}
