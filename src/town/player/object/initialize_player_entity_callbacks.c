#include "common.h"
#include "town/player/record.h"
#include "shared/object_node.h"
#include "shared/town_handler_entries.h"
#include "town/player/object.h"
#include "town/player.h"
#include "town/player/approach_player_angle_target_g01125.h"


extern void dispatch_selected_entry_if_nonzero(s32 *entries, struct TownPlayerRecord *record, struct SpriteFrameState *sprite);




/* Initialize the entity's callbacks, ID, position, and timer. */
void initialize_player_entity_callbacks(s32 entity_id, s32 x, s32 y) {
    TownPlayerRecord *entity = &scene_object_payload_alias;
    ObjectNodeHeader *node = NODE_HEADER(entity);
    struct SpriteFrameState *sprite = node->sprite;

    clear_object_velocity(node->position);
    dispatch_selected_entry_if_nonzero(approach_action_handler_table, entity, sprite);
    entity->action_callback = invoke_object_state_callback;
    entity->sub_callback = &approach_player_angle_target;
    entity->facing = entity_id & 0xFFF;
    entity->target_x = x;
    entity->target_y = y;
    entity->timer = 8;
}
