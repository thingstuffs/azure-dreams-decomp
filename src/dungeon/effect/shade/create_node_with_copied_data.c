#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/effect/shade.h"
#include "engine/node.h"

/* Allocate and initialize a node with the directed spell and its motion. */
void *create_motion_copy_sprite(DirectedMovementSpell *owner, ObjectPosition *origin)
{
    ObjectNodeHeader *node;
    MotionCopyQuadBody *fields;
    SpriteFrameState *display;
    ObjectPosition *node_data;

    node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != 0) {

        node->update_callback = update_fading_intensity_effect;
        register_node(node, draw_shaded_textured_quad);
        fields = NODE_BODY(node);
        fields->owner = owner;
        fields->timer = 0;
        fields->unk_06 = 0;
        fields->clut = CLUT_ID(240, 503);
        fields->intensity = 0;

        display = node->sprite;
        display->scale_x = display->scale_y = ONE;

        node_data = node->position;
        *node_data = *origin;
        return node;
    }
    return 0;
}
