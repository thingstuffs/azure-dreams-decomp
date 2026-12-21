#include "shared/object_node.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "slus.h"

/* Creates a black effect sprite at the view reference position. */
void create_black_sprite_at_view_reference(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
{
    ObjectNodeHeader *node;
    s16 *node_params;
    SpriteFrameState *effect;
    ObjectPosition *position;

    node = allocate_flagged_object_node(0x212);
    if (node != 0) {
        node_params = NODE_BODY(node);
        node_params[11] = 0x1E;
        node_params[12] = 0x1E;
        node->update_callback = select_boss_direction_frame;
        register_node(node, project_sprite_chain);

        effect = node->sprite;
        effect->depth_bias = 0;
        position = node->position;
        position->x.v = view_reference_entity.x.v;
        position->y.v = view_reference_entity.y.v;
        position->z.v = view_reference_entity.z.v;

        effect = node->sprite;
        effect->scale_y = 0x1000;
        effect->scale_x = 0x1000;
        effect->color.c.b = 0;
        effect->color.c.g = 0;
        effect->color.c.r = 0;
        effect->flags |= 0x80;
        select_record_entry_and_value(effect, effect_sprite_sources, 0);
    }
}
