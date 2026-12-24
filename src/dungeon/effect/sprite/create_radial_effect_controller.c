#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect/sprite.h"
#include "engine/node.h"


// Creates an object, assigns its data and payload, and increments the object count.
void create_radial_effect_controller(s32 color) {
    ObjectNodeHeader *node;
    RadialEffectState *state;

    node = allocate_list_node(NODE_SPRITE, &scene_object_list_anchor.next);
    if (node != 0) {
        g_dungeon_status.activity_counts.parts.pending_action_count += 1;
        node->update_callback = update_radial_effect;
        state = NODE_BODY(node);
        state->color = color;
    }
}
