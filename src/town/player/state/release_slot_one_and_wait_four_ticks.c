#include "town/player/indexed_action_entries.h"
#include "town/player/position_handlers.h"
#include "common.h"
#include "town/player/state/four_tick_waits_with_fixed_facing.h"
#include "shared/object_index_slots.h"
#include "shared/town_handler.h"
#include "shared/town_person_ids.h"
#include "town/player/object.h"
#include "town/player/state.h"
#include "town/player.h"

/* Selects its frames, clears slot 1's motion ID and active byte, stops the player and sets
 * resume_player_dispatch_on_timeout with a timer of 4. */
void release_slot_one_and_wait_four_ticks(TownPlayerRecord *player, ObjectPosition *position,
                                          struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(indexed_object_state_direction_frames, player, sprite);
    object_index_slots[TOWN_PERSON_PLAYER].motion_id = 0;
    object_index_slots[TOWN_PERSON_PLAYER].active = 0;
    player->sub_callback = resume_player_dispatch_on_timeout;
    player->timer = 4;
    clear_object_velocity(position);
}
