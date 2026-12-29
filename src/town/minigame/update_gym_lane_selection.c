#include "common.h"
#include "town/minigame/gym.h"
#include "shared/town_handler_entries.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "town/minigame.h"
#include "town/player.h"
#include "shared/pad_state.h"



/* Updates the three-choice selection and the object's vertical motion. */
void update_gym_lane_selection(struct TownPlayerRecord *unused, ObjectPosition *position)
{
    GameWork *button_base;
    s32 height_limit;

    button_base = &g_game_work;
    height_limit = query_ground_height(position);
    if (gym_lane_delay > 0) {
        gym_lane_delay--;
        view_reference_entity.velocity_x.v -= view_reference_entity.velocity_x.v >> 1;
    } else {
        s16 choice_index;
        u16 lane_x;
        s32 buttons;
        ObjectPosition *player_position;

        player_position = &view_reference_entity;
        choice_index = gym_lane;
        lane_x = gym_lane_positions[choice_index];
        buttons = button_base->controller.pressed;

        player_position->velocity_x.v = 0;
        player_position->x.w.i = lane_x;
        if ((buttons & PAD_LEFT) && choice_index != GYM_LANE_LEFT) {
            gym_lane--;
            player_position->velocity_x.v = WORLD_UNITS(-48);
            gym_lane_delay = 3;
            set_player_direction_frames(landing_direction_frames);
        } else if ((button_base->controller.pressed & PAD_RIGHT) && gym_lane < GYM_LANE_RIGHT) {
            gym_lane++;
            view_reference_entity.velocity_x.v = WORLD_UNITS(48);
            gym_lane_delay = 3;
            set_player_direction_frames(landing_direction_frames);
        } else if (reference_tile_object.flags & SPRITE_ANIM_DONE) {
            set_player_direction_frames(movement_interaction_direction_frames);
        }
    }

    position->velocity_z.v += 0x1D000;
    if (height_limit < position->z.w.i) {
        position->z.w.i = height_limit;
        position->velocity_z.v = 0;
    }
}
