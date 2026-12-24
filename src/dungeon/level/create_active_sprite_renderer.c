#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "dungeon/level.h"

/* The registered constructor initializes only this observed render prefix. */

/* SLUS entry17's initialization list calls this constructor with no arguments
 * and ignores v0. No return-value promise is inferred from the final stores. */
void create_active_sprite_renderer(void)
{
    ObjectNodeHeader *node;
    SpriteFrameState *render;

    node = allocate_flagged_object_node(NODE_SPRITE);
    if (node != 0) {
        render = node->sprite;
        node->update_callback = 0;
        register_node(node, render_active_sprite_parts_and_shadows);
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        render->scale_x = render->scale_y = ONE;
    }
}
