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
/* mia_storker_set: Creates a node and initializes its header and work data. */
void mia_storker_set(s32 timer, s32 variant, s32 x, s32 y)
{
    s16 work_value = timer;
    s16 work_byte = variant;
    s16 header_value_02 = x;
    s16 header_value_06 = y;
    ObjectNodeHeader *node;
    ObjectPosition *header;
    TownObjectRecord *work;
    SpriteFrameState *node_aux;
    if (test_resident_bitmap_bit(snf_truth) == 0)
        return;
    node = create_town_effect_object(&scene_object_list_anchor, 0, run_object_callback, turn_object_after_timeout);
    if (node == 0)
        return;
    header = node->position;
    node_aux = node->sprite;
    work = NODE_BODY(node);
    work->timer = work_value;
    work->variant = work_byte;
    header->x.w.i = header_value_02;
    header->y.w.i = header_value_06;
    header->z.w.i = query_lowered_transform_position(header);
    initialize_object_entries(work, node_aux, mia_storker_heading_entries);
    register_node_if_unregistered(work, project_sprite_chain);
}
