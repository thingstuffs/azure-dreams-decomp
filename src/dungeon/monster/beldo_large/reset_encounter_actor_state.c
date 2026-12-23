#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/actor/state.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"




/* Update the entity at its position and reset its state fields. */
void reset_encounter_actor_state(void)
{
    ObjectNodeHeader *root = beldo_actor_nodes;
    ActorRecord *entity;
    SpriteFrameState *sprite;

    entity = NODE_BODY(root);

    sprite = root->sprite;

    update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                  (entity->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
    update_actor_status_and_mp(entity);
    unlink_entity_node(entity);
    beldo_actor_nodes->update_callback = advance_encounter_actor_effect_phase;
    entity->action_id = 0;
    entity->action_timer = 0;
}
