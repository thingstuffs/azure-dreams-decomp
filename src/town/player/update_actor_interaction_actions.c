#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "shared/game_work.h"
#include "shared/position_views.h"
#include "town/player/coordinates.h"
#include "town.h"
#include "town/player.h"
#include "town/player/motion.h"
#include "town/player/position.h"
#include "town/player/state.h"
#include "town/shop.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"
#include "shared/pad_state.h"


/* Timed player action: may start a fall where the ground drops away; while the timer runs, a direction starts walking
 * and Triangle another action. On the special maps it only waits. */
void update_actor_interaction_actions(TownPlayerRecord *self_arg, ObjectPosition *position, SpriteFrameState *sprite) {
    TownPlayerRecord *self;
    SpriteFrameState *context;
    s16 target_value;
    s16 countdown;
    s16 busy_countdown;
    GameWork *state;

    context = sprite;
    state = &g_game_work;

    resolve_collision_axis_order(position);
    self = self_arg;

    apply_velocity_friction(position);
    if (is_in_monster_hut_map() == 0) {
        target_value = query_capped_surface_height(position, &position_query_scratch);
        if ((target_value - position->z.w.i) >= 4) {
            if (town_actor_control.collider.contact_counts[1] == 0) {
                initialize_action_object(self, position, context);
                return;
            }
        } else if (town_actor_control.collider.contact_counts[1] == 0) {
            set_height_and_slope_velocity(position, target_value, &position_query_scratch);
        }
        countdown = self->timer - 1;
        self->timer = countdown;
        if (countdown >= 0) {
            if (state->buttons & PAD_DIRECTIONS) {
                initialize_motion_action(self, position, context);
                return;
            }
            if (state->pressed_buttons & PAD_TRIANGLE) {
                begin_town_player_jump(self, position, context);
                return;
            }
            return;
        }
    } else {
        busy_countdown = self->timer - 1;
        self->timer = busy_countdown;
        if (busy_countdown >= 0) {
            return;
        }
    }
    start_player_standing(self, position, context);
}
