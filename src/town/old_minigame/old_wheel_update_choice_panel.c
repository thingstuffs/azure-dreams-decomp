#include "common.h"
#include "town/scene/animation.h"
#include "shared/sprite_frame_state.h"
#include "town/scene.h"
#include "town/devkit/old_minigame_imports.h"

#include "town/scene/value_total_data.h"

/* Slides panel choices and records a hit choice when the shared value is at least 1000. */
void old_wheel_update_choice_panel(BettingPanel *panel, ObjectPosition *position, LitMeshSprite *display) {
    BettingGame *game;
    s16 hit;

    game = panel->game;
    hit = 0;

    if (game->state == WHEEL_RESET) {
        panel->state = WHEEL_FIELD_COME;
    }

    if (scene_value_total >= OLD_WHEEL_BET_UNIT) {
        if (old_minigame_test_three_axis_box_overlap(&betting_panel_trigger_bounds, position) != 0) {
            hit = 1;
        } else {
            display->mesh_index = old_wheel_panel_mesh_indices[panel->index + WHEEL_IDLE_MESH_BASE];
        }
    }

    switch (panel->state) {
    case WHEEL_FIELD_COME:
    {
        s32 next_z;
        next_z = position->z.v - 0x80000;
        position->z.v = next_z;
        if (next_z <= 0) {
            position->z.v = 0;
            display->color.word = COLOR_NEUTRAL;
            panel->state = WHEEL_FIELD_OPEN;
        }
        return;
    }

    case WHEEL_FIELD_OPEN:
    {
        if (hit != 0 && panel->game->selection == WHEEL_NO_FIELD) {
            game->flags |= WHEEL_CHOICE_MADE;
            display->mesh_index = old_wheel_panel_mesh_indices[panel->index + WHEEL_CHOICE_MESH_BASE];
            game->selection = panel->index;
        }
        if (game->selection != WHEEL_NO_FIELD) {
            if (panel->game->selection ==
                panel->index) {
                panel->state = WHEEL_FIELD_CHOSEN;
                return;
            }
            panel->state = WHEEL_FIELD_GO;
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
            display->mesh_index = old_wheel_panel_mesh_indices[panel->index + WHEEL_CHOICE_MESH_BASE];
        }
        return;

    default:
        return;
    }
}
