#include "town/player/position_handlers.h"
#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player/object.h"
#include "town.h"
#include "town/player/motion.h"

/*
 * Starts a halfway move: selects its frames, clears the slot's motion ID and velocity, and sets
 * move_player_halfway_to_target with a timer of 20.
 */
void init_player_halfway_move_action(TownPlayerRecord *player, ObjectPosition *position,
                                     struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player_halfway_move_direction_frames, player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->timer = 20;
    clear_object_velocity((position));
    player->sub_callback = move_player_halfway_to_target;
}
