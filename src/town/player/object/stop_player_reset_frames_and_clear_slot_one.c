#include "shared/town_handler.h"
#include "shared/town_handler_entries.h"
#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_person_ids.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player.h"

/* Stop the player, select reset frames and schedule dispatch by mode. Clear slot one's motion ID and active flag. */
void stop_player_reset_frames_and_clear_slot_one(TownPlayerRecord *player, ObjectPosition *position,
                                                 SpriteFrameState *sprite) {
    clear_object_velocity((position));
    dispatch_selected_entry_if_nonzero(player_reset_direction_frames, player, sprite);
    player->sub_callback = dispatch_state_callback_by_mode;
    object_index_slots[TOWN_PERSON_PLAYER].motion_id = 0;
    object_index_slots[TOWN_PERSON_PLAYER].active = 0;
}
