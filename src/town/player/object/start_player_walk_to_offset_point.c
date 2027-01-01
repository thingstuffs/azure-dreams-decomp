#include "shared/town_handler.h"
#include "common.h"
#include "town/player/record.h"
#include "shared/object_node.h"
#include "shared/town_handler_entries.h"
#include "town/player/object.h"
#include "town/player.h"
#include "town/player/door_approach.h"
#include "shared/direction.h"

/* Stop the player, select walking frames and store the masked facing and target coordinates. Schedule eight ticks of
 * walking toward the offset point. */
void start_player_walk_to_offset_point(s32 facing, s32 x, s32 y) {
    TownPlayerRecord *entity = &town_player_record;
    ObjectNodeHeader *node = NODE_HEADER(entity);
    struct SpriteFrameState *sprite = node->sprite;

    clear_object_velocity(node->position);
    dispatch_selected_entry_if_nonzero(walk_direction_frames, entity, sprite);
    entity->action_callback = invoke_object_state_callback;
    entity->sub_callback = &walk_player_to_offset_point;
    entity->facing = facing & ANGLE_MASK;
    entity->target_x_or_item_subtype = x;
    entity->target_y_or_item_kind = y;
    entity->timer = 8;
}
