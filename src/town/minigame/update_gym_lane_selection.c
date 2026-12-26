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
void update_gym_lane_selection(struct TownPlayerRecord *unused, ObjectPosition *object)
{
    GameWork *button_base;
    s32 height_limit;

    button_base = &g_game_work;
    height_limit = query_lowered_transform_position(object);
    if (gym_lane_delay > 0) {
        gym_lane_delay--;
        view_reference_entity.velocity_x.v -= view_reference_entity.velocity_x.v >> 1;
    } else {
        s16 choice_index;
        u16 choice_id;
        s32 buttons;
        ObjectPosition *record_base;

        record_base = &view_reference_entity;
        choice_index = gym_lane;
        choice_id = gym_lane_positions[choice_index];
        buttons = button_base->pressed_buttons;

        record_base->velocity_x.v = 0;
        record_base->x.w.i = choice_id;
        if ((buttons & PAD_LEFT) && choice_index != 0) {
            gym_lane--;
            record_base->velocity_x.v = WORLD_UNITS(-48);
            gym_lane_delay = 3;
            apply_global_scene_value(landing_direction_frames);
        } else if ((button_base->pressed_buttons & PAD_RIGHT) && gym_lane < 2) {
            gym_lane++;
            view_reference_entity.velocity_x.v = WORLD_UNITS(48);
            gym_lane_delay = 3;
            apply_global_scene_value(landing_direction_frames);
        } else if (reference_tile_object.flags & SPRITE_ANIM_DONE) {
            apply_global_scene_value(movement_interaction_direction_frames);
        }
    }

    object->velocity_z.v += 0x1D000;
    if (height_limit < object->z.w.i) {
        object->z.w.i = height_limit;
        object->velocity_z.v = 0;
    }
}
