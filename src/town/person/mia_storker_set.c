#include "engine/node.h"
#include "script_symbols.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/position_views.h"
#include "town/person/position.h"
#include "engine/object.h"
#include "town/event/state.h"
#include "town/person/object.h"
#include "town/person/timed_actor_motion_g00677_api.h"
#include "town/person.h"
#include "town/person/action_heading_tables.h"
#include "shared/slus_callbacks.h"
/* Try to create the timed object at ground level at (x, y) with the given timer and variant. The snf_truth test
 * always passes. */
void mia_storker_set(s32 timer, s32 variant, s32 x, s32 y) {
    s16 start_timer = timer;
    s16 start_variant = variant;
    s16 start_x = x;
    s16 start_y = y;
    ObjectNodeHeader *node;
    ObjectPosition *position;
    TownObjectRecord *object;
    SpriteFrameState *sprite;
    if (test_resident_bitmap_bit(snf_truth) == 0)
        return;
    node = create_town_effect_object(&scene_object_list_anchor, NULL, run_object_state_and_facing_sprite,
                                     turn_object_after_timeout);
    if (node == NULL)
        return;
    position = node->position;
    sprite = node->sprite;
    object = NODE_BODY(node);
    object->timer = start_timer;
    object->variant = start_variant;
    position->x.w.i = start_x;
    position->y.w.i = start_y;
    position->z.w.i = query_ground_height(position);
    set_direction_animations(object, sprite, mia_storker_heading_entries);
    register_node_if_unregistered(object, project_sprite_chain);
}
