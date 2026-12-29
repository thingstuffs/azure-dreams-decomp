#include "shared/object_node.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "slus.h"

/* Creates a hidden helper at the player's position that sets the player's animation for their facing at its frame 2,
 * then removes itself. */
void schedule_player_frame_change(void)
{
    ObjectNodeHeader *node;
    s16 *node_params;
    SpriteFrameState *effect;
    ObjectPosition *position;

    node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != 0) {
        node_params = NODE_BODY(node);
        node_params[11] = 0x1E;
        node_params[12] = 0x1E;
        node->update_callback = select_player_frame_for_facing;
        register_node(node, project_sprite_chain);

        effect = node->sprite;
        effect->depth_bias = 0;
        position = node->position;
        position->x.v = view_reference_entity.x.v;
        position->y.v = view_reference_entity.y.v;
        position->z.v = view_reference_entity.z.v;

        effect = node->sprite;
        effect->scale_x = effect->scale_y = ONE;
        effect->color.c.r = effect->color.c.g = effect->color.c.b = 0;
        effect->flags |= SPRITE_HIDDEN;
        select_record_entry_and_value(effect, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
    }
}
