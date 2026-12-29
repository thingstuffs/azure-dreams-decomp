#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/actor/state.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"




/* Free Beldo's tile, take Beldo out of the actor ring and hand its node to update_beldo_shrink_and_exit. */
void unlink_beldo_and_start_shrink_effect(void)
{
    ObjectNodeHeader *root = beldo_actor_node;
    ActorRecord *entity;
    SpriteFrameState *sprite;

    entity = NODE_BODY(root);

    sprite = root->sprite;

    update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                  (entity->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
    update_actor_status_and_mp(entity);
    unlink_entity_node(entity);
    beldo_actor_node->update_callback = update_beldo_shrink_and_exit;
    entity->action_id = BELDO_EFFECT_SHRINK;
    entity->action_timer = 0;
}
