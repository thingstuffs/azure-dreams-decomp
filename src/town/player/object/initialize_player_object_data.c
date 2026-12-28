#include "shared/town_handler.h"
#include "common.h"
#include "town/player/record.h"
struct TownPlayerRecord;
#include "shared/action_handler_tables_data.h"
#include "shared/object_node.h"
#include "town/player/object.h"
#include "town/player.h"



/* Stops the town player, selects standing frames and starts a scene action handled by
 * update_standing_player_and_item_menu. */
void stop_player_and_return_to_standing(void) {
    TownPlayerRecord *dataBuffer;
    ObjectNodeHeader *bufferHeader;
    SpriteFrameState *headerValue0C;
    ObjectPosition *position;

    dataBuffer = &town_player_record;
    bufferHeader = NODE_HEADER(dataBuffer);
    position = bufferHeader->position;
    headerValue0C = bufferHeader->sprite;
    clear_object_velocity(position);
    dispatch_selected_entry_if_nonzero(standing_direction_frames, dataBuffer, headerValue0C);
    start_player_standing(dataBuffer, position, headerValue0C);
}
