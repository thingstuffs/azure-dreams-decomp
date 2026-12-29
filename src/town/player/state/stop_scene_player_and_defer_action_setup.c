#include "shared/town_handler.h"
#include "common.h"
#include "town/player/record.h"
#include "town/player/motion.h"
struct TownPlayerRecord;
#include "shared/action_handler_tables_data.h"
#include "shared/object_node.h"
#include "town/player/object.h"
#include "town/player/state.h"
#include "town/player.h"
#include "town/scene/hooks.h"





/*
 * Stops the player for a minigame step: clears velocity, sets standing frames and a no-op action, queues
 * start_player_standing.
 */
void stop_scene_player_and_defer_action_setup(void) {
    TownPlayerRecord *object;
    ObjectNodeHeader *object_header;
    SpriteFrameState *sprite;

    object = &town_player_record;
    object_header = NODE_HEADER(object);
    sprite = object_header->sprite;
    clear_object_velocity(object_header->position);
    dispatch_selected_entry_if_nonzero(standing_direction_frames, object, sprite);
    town_player_record.action_callback = no_op_town_player_update;
    town_player_action_callback = start_player_standing;
}
