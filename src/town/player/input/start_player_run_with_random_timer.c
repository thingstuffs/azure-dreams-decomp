#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "town/player/object.h"

#include "engine/window.h"
#include "town/player/input.h"

/* Start running: accelerate toward the input angle, select run frames, set the running action and a timer of 12 or
 * 13. */
void start_player_run_with_random_timer(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    player->step_sound_timer = 6;
    store_input_angle(player);
    accelerate_toward_input_angle(position);
    dispatch_selected_entry_if_nonzero(run_direction_frames, player, sprite);
    player->action_callback = update_actor_input_and_interaction;
    player->timer = scale_random_by_limit(2) + 12;
}
