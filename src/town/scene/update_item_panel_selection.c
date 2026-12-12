#include "common.h"
#include "town/scene/animation.h"
#include "shared/sprite_frame_state.h"
#include "town/scene.h"
#include "town/devkit/old_minigame_imports.h"

#include "town/scene/value_total_data.h"
extern u8 D_805300C4[0x100];

/* Slides panel choices and records a hit choice when the shared value is at least 1000. */
void update_item_panel_selection(BettingPanel *control_data, ObjectPosition *value_data, LitMeshSprite *output_data) {
    BettingGame *game;
    s16 called;
    s16 state;
    u16 flags;

    game = control_data->game;
    called = 0;

    if (game->state == 0) {
        control_data->state = 0;
    }

    if (scene_value_total >= 1000U) {
        if (func_80252550(D_805300C4, value_data) != 0) {
            called = 1;
        } else {
            output_data->mesh_index = item_panel_state_sprite_sources[control_data->index + 3];
        }
    }

    state = control_data->state;
    switch (state) {
    case 0:
    {
        s32 value;
        value = value_data->z.v - 0x80000;
        value_data->z.v = value;
        if (value <= 0) {
            value_data->z.v = 0;
            output_data->color.word = 0x808080;
            control_data->state = 1;
        }
        return;
    }

    case 1:
    {
        s32 called_v0;
        called_v0 = called;
        if (called_v0 != 0 && control_data->game->selection == 3) {
            game->flags |= 1;
            output_data->mesh_index = item_panel_state_sprite_sources[control_data->index + 6];
            game->selection = ((u16)control_data->index);
        }
        if (game->selection != 3) {
            if (control_data->game->selection ==
                control_data->index) {
                control_data->state = 3;
                return;
            }
            control_data->state = 2;
        }
        return;
    }

    case 2:
    {
        s32 value;
        value = value_data->z.v + 0x80000;
        value_data->z.v = value;
        if (value > 0x3FFFFF) {
            value_data->z.v = 0x400000;
        }
        return;
    }

    case 3:
        flags = game->flags;
        if (flags & 1) {
            game->flags = flags | 1;
            output_data->mesh_index = item_panel_state_sprite_sources[control_data->index + 6];
        }
        return;

    default:
        return;
    }
}
