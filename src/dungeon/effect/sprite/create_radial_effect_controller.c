#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect/sprite.h"
#include "engine/node.h"


// Creates a radial effect controller with the given color and counts one more pending action.
void create_radial_effect_controller(s32 color) {
    ObjectNodeHeader *node;
    RadialEffectState *body;

    node = allocate_list_node(NODE_SPRITE, &scene_object_list_anchor.next);
    if (node != 0) {
        g_dungeon_status.activity_counts.parts.pending_action_count += 1;
        node->update_callback = update_radial_effect;
        body = NODE_BODY(node);
        body->color = color;
    }
}
