#include "shared/town_handler.h"
#include "common.h"
#include "town/player/record.h"
struct TownPlayerRecord;
#include "shared/action_handler_tables_data.h"
#include "shared/object_node.h"
#include "town/player/object.h"
#include "town/player.h"



/* Clears the player's entity fields, selects its scene handlers, and initializes its action record. */
void initialize_player_object_data(void) {
    TownPlayerRecord *dataBuffer;
    ObjectNodeHeader *bufferHeader;
    SpriteFrameState *headerValue0C;
    ObjectPosition *position;

    dataBuffer = &scene_object_payload_alias;
    bufferHeader = NODE_HEADER(dataBuffer);
    position = bufferHeader->position;
    headerValue0C = bufferHeader->sprite;
    clear_object_velocity(position);
    dispatch_selected_entry_if_nonzero(town_scene_record_handlers, dataBuffer, headerValue0C);
    initialize_scene_action_record(dataBuffer, position, headerValue0C);
}
