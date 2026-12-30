#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "dungeon/level.h"

/* Creates the node that draws the active sprite parts and their shadows. */
void create_active_sprite_renderer(void) {
    ObjectNodeHeader *node;
    SpriteFrameState *render;

    node = alloc_flagged_object_node(NODE_SPRITE);
    if (node != NULL) {
        render = node->sprite;
        node->update_callback = NULL;
        register_node(node, draw_active_sprite_parts_and_shadows);
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        render->scale_x = render->scale_y = ONE;
    }
}
