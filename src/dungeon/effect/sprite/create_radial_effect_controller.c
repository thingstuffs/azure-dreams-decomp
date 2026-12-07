#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect/sprite.h"
#include "engine/node.h"


// Creates an object, assigns its data and payload, and increments the object count.
void create_radial_effect_controller(s32 color) {
    ObjectNodeHeader *node;
    RadialEffectState *state;

    node = (ObjectNodeHeader *)allocate_list_node(2, &scene_object_list_anchor.next);
    if (node != 0) {
        g_dungeon_status.activity_counts.parts.pending_action_count += 1;
        node->update_callback = D_800D7A78;
        state = NODE_BODY(node);
        state->color = color;
    }
}
