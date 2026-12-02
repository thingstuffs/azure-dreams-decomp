#include "common.h"
#include "town/player/record.h"
#include "shared/object_node.h"
#include "shared/town_handler_entries.h"
#include "town/player/object.h"
#include "town/player.h"


extern void dispatch_selected_entry_if_nonzero(void *entries, struct TownPlayerRecord *record,void *handler_param);

extern s32 scene_object_payload_alias;



/* Initialize the entity's callbacks, ID, position, and timer. */
void initialize_player_entity_callbacks(s32 entity_id, s32 x, s32 y) {
    TownPlayerRecord *entity = (TownPlayerRecord *)&scene_object_payload_alias;
    ObjectNodeHeader *node = NODE_HEADER(entity);
    struct SpriteFrameState *sprite = node->sprite;

    clear_object_velocity(node->position);
    dispatch_selected_entry_if_nonzero(approach_action_handler_table, entity, sprite);
    entity->action_callback = invoke_object_state_callback;
    entity->sub_callback = &D_8009A724;
    entity->facing = entity_id & 0xFFF;
    entity->target_x = x;
    entity->target_y = y;
    entity->timer = 8;
}
