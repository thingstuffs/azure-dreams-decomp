#include "shared/town_handler.h"
#include "common.h"
#include "town/player/record.h"
#include "shared/object_node.h"
#include "town/player/approach_player_angle_target_g01125.h"
#include "shared/town_handler_entries.h"
#include "town.h"
#include "town/player.h"
#include "town/player/object.h"
#include "shared/direction.h"





/* Sends the player walking to X and Y: sets the facing, walk frames and callbacks, with a timer of 16. */
void start_timed_player_walk_to_xy(s32 entity_id, s32 x, s32 y) {
    TownPlayerRecord *entity = &town_player_record;
    ObjectNodeHeader *node = NODE_HEADER(entity);
    struct SpriteFrameState *sprite = node->sprite;

    clear_object_velocity(node->position);
    dispatch_selected_entry_if_nonzero(walk_direction_frames, entity, sprite);
    entity->action_callback = invoke_object_state_callback;
    entity->sub_callback = &walk_player_to_target_point;
    entity->facing = entity_id & ANGLE_MASK;
    entity->target_x = x;
    entity->target_y = y;
    entity->timer = 0x10;
}
