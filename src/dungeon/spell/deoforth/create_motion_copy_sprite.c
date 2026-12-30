#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/effect/shade.h"
#include "engine/node.h"
#include "dungeon/effect.h"

/* Allocate and initialize a node with the directed spell and its motion. */
void *create_motion_copy_sprite(DirectedMovementSpell *owner, ObjectPosition *origin) {
    ObjectNodeHeader *node;
    MotionCopyQuadBody *quad;
    SpriteFrameState *display;
    ObjectPosition *position;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {

        node->update_callback = update_fading_intensity_effect;
        register_node(node, draw_shaded_textured_quad);
        quad = NODE_BODY(node);
        quad->owner = owner;
        quad->timer = 0;
        quad->unk_06 = 0;
        quad->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        quad->intensity = 0;

        display = node->sprite;
        display->scale_x = display->scale_y = ONE;

        position = node->position;
        *position = *origin;
        return node;
    }
    return NULL;
}
