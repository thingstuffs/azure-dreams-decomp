#include "town/player.h"
struct TownPlayerRecord;
#include "common.h"
#include "shared/action_handler_tables_data.h"
#include "shared/object_node.h"
#include "engine/script.h"
#include "town/player/object.h"
#include "town/player/action_initializers.h"

extern void dispatch_selected_entry_if_nonzero(void *entries, struct TownPlayerRecord *record,void *handler_param);

extern u8 scene_object_payload_alias[];

/* Set the block's 12-bit value and apply its header parameters. */
void set_player_block_value(s32 value)
{
    void *block;
    ObjectNodeHeader *header;
    struct SpriteFrameState *sprite;
    ObjectPosition *header_param_08;

    block = scene_object_payload_alias;
    header = NODE_HEADER(block);
    header_param_08 = header->position;
    sprite = header->sprite;
    clear_object_velocity(header_param_08);
    *(s16 *)((s8 *)block + 0x10) = value & 0xFFF;
    dispatch_selected_entry_if_nonzero(town_scene_record_handlers, block, sprite);
    init_motion_action_callback(block, header_param_08, sprite);
    call_script(player_block_value_script);
}
