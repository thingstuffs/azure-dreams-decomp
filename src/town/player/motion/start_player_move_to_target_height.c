#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player/object.h"
#include "town/player.h"
#include "town/player/motion/target_height_and_spinning_approach.h"

#include "town/player/object/entity_record_fields.h"

/* Selects the move frames, clears the slot's motion ID and velocity, and sets move_player_toward_target with a timer
 * of 10. */
void start_player_move_to_target_height(TownPlayerRecord *player, ObjectPosition *position,
                                        struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(target_move_direction_frames, player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->timer = 10;
    clear_object_velocity((position));
    player->sub_callback = &move_player_toward_target;
}
