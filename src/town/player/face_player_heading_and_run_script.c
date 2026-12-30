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
#include "town/map/door/entry_and_transitions.h"
#include "shared/direction.h"



/* Stop the player, turn them to the heading in standing frames, set up the motion action callback and call
 * player_block_value_script. */
void face_player_heading_and_run_script(s32 heading)
{
    TownPlayerRecord *player;
    ObjectNodeHeader *header;
    struct SpriteFrameState *sprite;
    ObjectPosition *position;

    player = &town_player_record;
    header = NODE_HEADER(player);
    position = header->position;
    sprite = header->sprite;
    clear_object_velocity(position);
    player->facing = heading & ANGLE_MASK;
    dispatch_selected_entry_if_nonzero(standing_direction_frames, player, sprite);
    init_motion_action_callback(player, position, sprite);
    call_script(player_block_value_script);
}
