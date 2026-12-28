#include "shared/town_handler.h"
#include "common.h"
#include "town/player/record.h"
struct TownPlayerRecord;
#include "shared/action_handler_tables_data.h"
#include "shared/object_node.h"
#include "town/player/object.h"
#include "town/data.h"
#include "town/player.h"
#include "town/player/position_handlers.h"



/* Stops the player in standing frames, clears town_player_target_adjustment and sets init_player_halfway_move_action
 * to run next. */
void initialize_global_player_object(void)
{
    TownPlayerRecord *object;
    ObjectNodeHeader *object_header;
    SpriteFrameState *sprite;

    object = &town_player_record;
    object_header = NODE_HEADER(object);
    sprite = object_header->sprite;
    clear_object_velocity(object_header->position);
    dispatch_selected_entry_if_nonzero(standing_direction_frames, object, sprite);
    town_player_target_adjustment = 0;
    town_player_record.action_callback = invoke_object_state_callback;
    object->sub_callback = init_player_halfway_move_action;
}
