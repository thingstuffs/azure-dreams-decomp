#include "town/player/indexed_action_entries.h"
#include "common.h"
#include "town/player/state/four_tick_waits_with_fixed_facing.h"
#include "town/player/scene_action_setup.h"
#include "shared/object_index_slots.h"
#include "shared/town_handler.h"
#include "town/player/object.h"
#include "town.h"
#include "town/player/state.h"
#include "town/player.h"
#include "shared/town_person_ids.h"

/* Select stopped_target_action_direction_frames, stop the player and clear slot one's motion ID and active flag. Set
 * a 21-tick wait before resuming player dispatch. */
void release_slot_one_and_wait_twenty_one_ticks(TownPlayerRecord *player, struct ObjectPosition *position,
                                                struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(stopped_target_action_direction_frames, player, sprite);
    object_index_slots[TOWN_PERSON_PLAYER].motion_id = 0;
    object_index_slots[TOWN_PERSON_PLAYER].active = 0;
    player->sub_callback = resume_player_dispatch_on_timeout;
    player->timer = 21;
    clear_object_velocity(position);
}
