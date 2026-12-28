#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "town/player/position_handlers.h"
#include "town/player/motion.h"

#include "shared/sprite_frame_state.h"
#include "town/player/input.h"

/* Start walking: store the input angle, speed up toward it, select walk frames and set dispatch_actor_input_actions. */
void initialize_motion_action(TownPlayerRecord *entity, struct ObjectPosition *motion, SpriteFrameState *sprite) {
    entity->step_sound_timer = 6;
    store_input_angle(entity);
    accelerate_toward_input_with_speed_cap(motion);
    dispatch_selected_entry_if_nonzero(walk_direction_frames, entity, sprite);
    entity->action_callback = dispatch_actor_input_actions;
}
