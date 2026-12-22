#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "town/player/object.h"

#include "engine/window.h"
#include "town/player/input.h"



/* Initialize the object state, motion, behavior data, and counter. */
void initialize_randomized_object_action(TownPlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite) {
    player->step_sound_timer = 6;
    store_input_angle(player);
    accelerate_toward_input_angle(motion);
    dispatch_selected_entry_if_nonzero(randomized_action_direction_frames, player, sprite);
    player->action_callback = update_actor_input_and_interaction;
    player->timer = scale_random_by_limit(2) + 0xC;
}
