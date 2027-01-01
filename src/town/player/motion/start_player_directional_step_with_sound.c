#include "shared/town_handler_entries.h"
#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_handler.h"
#include "shared/town_person_ids.h"
#include "slus.h"
#include "slus/data.h"
#include "town/player/object.h"
#include "town/data.h"
#include "town/player/motion.h"

/* Start a short move in the facing of the slot's motion parameter: select frames, clear slot 1's motion ID and the
 * player's velocity, and play sound 0x519. */
void start_player_directional_step_with_sound(TownPlayerRecord *player, ObjectPosition *position,
                                              struct SpriteFrameState *sprite) {
    ObjectIndexSlot *entries;
    u16 facing;

    dispatch_selected_entry_if_nonzero(periodic_action_direction_frames, player, sprite);
    entries = object_index_slots;
    entries[TOWN_PERSON_PLAYER].motion_id = 0;
    facing = town_facing_angles[entries[player->slot].motion_param];
    player->sub_callback = move_entity_in_current_direction;
    player->timer = 3;
    player->facing = facing;
    clear_object_velocity(position);
    SD_Call(AUDIO_TOWN_MOVEMENT);
}
