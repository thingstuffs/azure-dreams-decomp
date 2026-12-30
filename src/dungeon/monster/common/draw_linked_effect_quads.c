
struct SpriteFrameState;

struct ObjectPosition;
#include "common.h"
#include "shared/object_node.h"
#include "dungeon/effect/shade.h"

/* Projects depth-sliced quads for each linked node using its position and rendering state. */
s32 draw_linked_effect_quads(struct RadialEffectSegmentBody *segment, struct ObjectPosition *position,
                             struct SpriteFrameState *sprite) {
    ObjectNodeHeader *next;
    do {
        project_depth_sliced_quads(segment, position, sprite, 0);
        next = NODE_HEADER(segment)->chain_next;
        if (next == NULL) break;
        segment = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    } while (1);
    return 0;
}
