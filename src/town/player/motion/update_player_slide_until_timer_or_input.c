#include "shared/position_query.h"
struct TownPlayerRecord;
#include "common.h"
#include "town/scene/collision.h"
#include "shared/game_work.h"
#include "town/player/coordinates.h"
#include "town/event.h"
#include "town/event/object.h"
#include "town/player/motion.h"
#include "town/player/position.h"
#include "town/player/input/ground_actions_while_holding_circle.h"
#include "town/player.h"
#include "town/player/begin_town_player_actions.h"
#include "shared/pad_state.h"
#include "town/map/surface_queries.h"

struct SVECTOR;

/* Update the player in a timed ground action: fall off a drop or follow the slope, and leave it on time-out, a
 * direction input or Triangle. */
void update_player_slide_until_timer_or_input(TownPlayerRecord *player, ObjectPosition *position,
                                              SpriteFrameState *sprite) {
    GameWork *game_work = &g_game_work;
    s16 surface_height;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    surface_height = query_capped_surface_height(position, &position_query_scratch);

    if ((surface_height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            init_action_object(player, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
        set_height_and_slope_velocity(position, surface_height, &position_query_scratch);
    }

    player->timer--;
    if (player->timer < 0) {
        start_player_standing(player, position, sprite);
        return;
    }

    if (game_work->controller.held & PAD_DIRECTIONS) {
        init_motion_action(player, position, sprite);
        return;
    }

    if (game_work->controller.pressed & PAD_TRIANGLE) {
        begin_town_player_jump(player, position, sprite);
        return;
    }

    update_orbit_and_draw_effects(position);
}
