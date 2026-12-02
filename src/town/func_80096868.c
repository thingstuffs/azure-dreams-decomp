#include "town/player/action_initializers.h"
/* Recovered retail twin. */
#include "common.h"
#include "m2c_compat.h"
#include "shared/town_object.h"

#include "town/player/call_the_handler_selects_nonzero_entry_api.h"
#include "engine/window.h"
#include "town.h"
#include "town/data.h"
#include "shared/sprite_frame_state.h"
#include "town/player.h"

#include "town/player/periodic_action_effect_g00533_api.h"


void init_input_angle_random_timer_action(TownPlayerRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    object->step_sound_timer = 6;
    store_input_angle(object);
    accelerate_toward_input_angle(motion);
    dispatch_selected_entry_if_nonzero(&player_event_handler_entries, object, sprite);
    object->action_callback = reset_action_handler_on_flag;
    object->timer = (s16) (scale_random_by_limit(2) + 0xC);
}
