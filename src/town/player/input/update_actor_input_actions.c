#include "shared/town_handler.h"
#include "dungeon/actor/object.h"
#include "town/scene/collision.h"
struct TownPlayerRecord;
#include "script_symbols.h"
#include "shared/position_query.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "town/player/coordinates.h"
#include "engine/object.h"
#include "town/player.h"
#include "town/player/input.h"
#include "town/player/position.h"
#include "town.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"
#include "shared/pad_state.h"
#include "town/map/surface_queries.h"

/* Check the floor before choosing an action. A lower-face contact (contact_counts[1]) skips both height and slope
 * adjustment and the drop response. Otherwise a drop of at least four units starts a fall at once. Triangle jumps
 * first. Cross checks adjacent entries before attack availability. Without Cross, a positive direction match skips
 * the fallback. */
void update_actor_input_actions(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite)
{
    GameWork *game_work = &g_game_work;
    s16 ground_height;
    s32 state_flags;
    s32 check_result;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    ground_height = query_capped_surface_height(position, &position_query_scratch);
    if ((ground_height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            initialize_action_object(player, position, sprite);
            return;
        }
    }
    else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
        set_height_and_slope_velocity(position, ground_height, &position_query_scratch);
    }

    state_flags = game_work->controller.pressed;
    if (state_flags & PAD_TRIANGLE) {
        begin_town_player_jump(player, position, sprite);
        return;
    }
    if (state_flags & PAD_CROSS) {
        check_result = select_adjacent_source_entry(player, &town_actor_control.collider);
        if (check_result != ADJACENT_NONE) {
            if (check_result == ADJACENT_OVERHEAD) {
                begin_town_player_carry(player, position, sprite);
                return;
            }
            begin_town_player_pickup(player, position, sprite);
            return;
        }
        if (test_resident_bitmap_bit(F_t_attack_enable) != 0) {
            begin_town_attack_wind_up(player, position, sprite);
            return;
        }
    }
    else {
        if (game_work->controller.held & PAD_DIRECTIONS) {
            store_input_angle(player);
            if (select_entry_by_input_direction(&town_actor_control.collider) > DIRECTION_ENTRY_NONE) {
                return;
            }
        }
        initialize_interaction_fallback_action(player, position, sprite);
    }

}
