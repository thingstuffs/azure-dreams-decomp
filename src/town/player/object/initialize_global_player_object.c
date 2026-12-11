#include "common.h"
#include "town/player/record.h"
struct TownPlayerRecord;
#include "shared/action_handler_tables_data.h"
#include "shared/object_node.h"
#include "town/player/object.h"
#include "town/data.h"
#include "town/player.h"
#include "town/player/position_handlers.h"

extern void dispatch_selected_entry_if_nonzero(s32 *entries, struct TownPlayerRecord *record, struct SpriteFrameState *sprite);


/* Initializes the global object and resets its state pointers and flag. */
void initialize_global_player_object(void)
{
    TownPlayerRecord *object;
    ObjectNodeHeader *object_header;
    SpriteFrameState *sprite;

    object = &scene_object_payload_alias;
    object_header = NODE_HEADER(object);
    sprite = object_header->sprite;
    clear_object_velocity(*(s32 *)&object_header->position);
    dispatch_selected_entry_if_nonzero(town_scene_record_handlers, object, sprite);
    town_player_target_adjustment = 0;
    scene_object_payload_alias.action_callback = invoke_object_state_callback;
    object->sub_callback = init_player_halfway_move_action;
}
