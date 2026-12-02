#include "common.h"
#include "town/player/record.h"
struct TownPlayerRecord;
#include "shared/action_handler_tables_data.h"
#include "shared/object_node.h"
#include "town/player/object.h"
#include "town/player.h"

extern void dispatch_selected_entry_if_nonzero(void *entries, struct TownPlayerRecord *record,void *handler_param);

extern u8 scene_object_payload_alias[];

/* Clears the player's entity fields, selects its scene handlers, and initializes its action record. */
void initialize_player_object_data(void) {
    TownPlayerRecord *dataBuffer;
    ObjectNodeHeader *bufferHeader;
    SpriteFrameState *headerValue0C;
    ObjectPosition *headerValue08;

    dataBuffer = (TownPlayerRecord *)scene_object_payload_alias;
    bufferHeader = NODE_HEADER(dataBuffer);
    headerValue08 = bufferHeader->position;
    headerValue0C = bufferHeader->sprite;
    clear_object_velocity(headerValue08);
    dispatch_selected_entry_if_nonzero(town_scene_record_handlers, dataBuffer, headerValue0C);
    initialize_scene_action_record(dataBuffer, headerValue08, headerValue0C);
}
