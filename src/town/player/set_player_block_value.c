#include "shared/town_handler.h"
#include "town/player.h"
#include "town/player/record.h"
struct TownPlayerRecord;
#include "common.h"
#include "shared/action_handler_tables_data.h"
#include "shared/object_node.h"
#include "engine/script.h"
#include "town/player/object.h"
#include "town/player/action_initializers.h"
#include "town/map/door.h"



/* Set the block's 12-bit value and apply its header parameters. */
void set_player_block_value(s32 heading)
{
    TownPlayerRecord *block;
    ObjectNodeHeader *header;
    struct SpriteFrameState *sprite;
    ObjectPosition *position;

    block = &scene_object_payload_alias;
    header = NODE_HEADER(block);
    position = header->position;
    sprite = header->sprite;
    clear_object_velocity(position);
    block->facing = heading & 0xFFF;
    dispatch_selected_entry_if_nonzero(town_scene_record_handlers, block, sprite);
    init_motion_action_callback(block, position, sprite);
    call_script(player_block_value_script);
}
