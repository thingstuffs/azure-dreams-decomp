#include "shared/town_handler.h"
#include "town/player/action_initializers.h"
#include "common.h"
#include "shared/town_object.h"

#include "engine/window.h"
#include "town.h"
#include "town/data.h"
#include "shared/sprite_frame_state.h"
#include "town/player.h"

#include "town/player/periodic_action_effect_g00533_api.h"

/* Accelerate along the input direction and start the swimsuit action. The timer delays the first burst of effects. */
void init_input_angle_random_timer_action(TownPlayerRecord *player, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    player->step_sound_timer = 6;
    store_input_angle(player);
    accelerate_toward_input_angle(position);
    dispatch_selected_entry_if_nonzero(short_countdown_direction_frames, player, sprite);
    player->action_callback = update_player_periodic_effect_and_check_anim_done;
    player->timer = scale_random_by_limit(2) + 12;
}
