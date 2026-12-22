#include "shared/town_handler.h"
#include "town/player/position_handlers.h"
#include "common.h"
#include "shared/game_work.h"
#include "town.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/input.h"
#include "town/scene/collision.h"
#include "shared/pad_state.h"

/* Updates the town object and dispatches its action based on input and state. */
void update_town_object_from_input(TownPlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite)
{
    GameWork *input = &g_game_work;

    resolve_collision_axis_order(motion);
    store_input_angle(player);
    accelerate_toward_input_keep_speed(motion);

    if (town_actor_control.collider.pending_flags[0] != 0) {
        motion->velocity_z.v = 0;
        copy_z_to_collision_motion(motion);
    } else {
        add_vertical_gravity(motion);
    }

    if (((u32)input->pressed_buttons) & PAD_CROSS) {
        init_sound_threshold_action(player, motion, sprite);
        return;
    }

    if (motion->velocity_z.v >= 0) {
        initialize_threshold_interaction_object(player, motion, sprite);
    }
}
