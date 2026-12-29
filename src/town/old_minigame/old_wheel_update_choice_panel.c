#include "common.h"
#include "town/scene/animation.h"
#include "shared/sprite_frame_state.h"
#include "town/scene.h"
#include "town/devkit/old_minigame_imports.h"

#include "town/scene/value_total_data.h"

/* Slides panel choices and records a hit choice when the shared value is at least 1000. */
void old_wheel_update_choice_panel(BettingPanel *control_data, ObjectPosition *position, LitMeshSprite *output_data) {
    BettingGame *game;
    s16 hit;

    game = control_data->game;
    hit = 0;

    if (game->state == WHEEL_RESET) {
        control_data->state = WHEEL_FIELD_COME;
    }

    if (scene_value_total >= OLD_WHEEL_BET_UNIT) {
        if (test_three_axis_box_overlap_80252550(&betting_panel_trigger_bounds, position) != 0) {
            hit = 1;
        } else {
            output_data->mesh_index = old_wheel_panel_mesh_indices[control_data->index + WHEEL_IDLE_MESH_BASE];
        }
    }

    switch (control_data->state) {
    case WHEEL_FIELD_COME:
    {
        s32 next_z;
        next_z = position->z.v - 0x80000;
        position->z.v = next_z;
        if (next_z <= 0) {
            position->z.v = 0;
            output_data->color.word = COLOR_NEUTRAL;
            control_data->state = WHEEL_FIELD_OPEN;
        }
        return;
    }

    case WHEEL_FIELD_OPEN:
    {
        if (hit != 0 && control_data->game->selection == WHEEL_NO_FIELD) {
            game->flags |= WHEEL_CHOICE_MADE;
            output_data->mesh_index = old_wheel_panel_mesh_indices[control_data->index + WHEEL_CHOICE_MESH_BASE];
            game->selection = control_data->index;
        }
        if (game->selection != WHEEL_NO_FIELD) {
            if (control_data->game->selection ==
                control_data->index) {
                control_data->state = WHEEL_FIELD_CHOSEN;
                return;
            }
            control_data->state = WHEEL_FIELD_GO;
        }
        return;
    }

    case WHEEL_FIELD_GO:
    {
        position->z.v += WORLD_UNITS(8);
        if (position->z.v > 0x3FFFFF) {
            position->z.v = WORLD_UNITS(64);
        }
        return;
    }

    case WHEEL_FIELD_CHOSEN:
        if (game->flags & WHEEL_CHOICE_MADE) {
            game->flags |= WHEEL_CHOICE_MADE;
            output_data->mesh_index = old_wheel_panel_mesh_indices[control_data->index + WHEEL_CHOICE_MESH_BASE];
        }
        return;

    default:
        return;
    }
}
