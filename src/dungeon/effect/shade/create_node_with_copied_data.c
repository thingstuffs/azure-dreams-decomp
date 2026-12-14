#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/effect/shade.h"
#include "engine/node.h"

/* Allocate and initialize a node with the directed spell and its motion. */
void *create_motion_copy_sprite(DirectedMovementSpell *owner, ObjectPosition *initial_data)
{
    ObjectNodeHeader *node;
    MotionCopyQuadBody *fields;
    SpriteFrameState *display;
    ObjectPosition *node_data;

    node = allocate_flagged_object_node(0x212);
    if (node != 0) {

        node->update_callback = D_800240C0;
        register_node(node, D_800241D4);
        fields = NODE_BODY(node);
        fields->owner = owner;
        fields->timer = 0;
        fields->unk_06 = 0;
        fields->clut = 0x7DCF;
        fields->intensity = 0;

        display = node->sprite;
        display->scale_y = 0x1000;
        display->scale_x = 0x1000;

        node_data = node->position;
        *node_data = *initial_data;
        return node;
    }
    return 0;
}
