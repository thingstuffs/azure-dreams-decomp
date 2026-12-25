/* The state two flag test reads the flags through the pointer controller_flags, which keeps the read after
 * the write to devkit_player_record.facing as in the original. */
#include "common.h"
#include "shared/game_state.h"
#include "town/scene/collection.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"

#include "town/scene/score_sprite_data.h"
#include "town/scene/object.h"
#include "shared/object_node_flags.h"
#include "shared/direction.h"


/* Runs the older tako game: calls its three targets by the timing table and keeps the best score. */
void old_tako_update_controller(TownScoreCounterBody *town_state)
{
    RisingScorePanelNode *actor;
    s32 i;
    s32 value;
    s32 color;
    SpriteColor *tint;
    s32 x;
    s32 y;

    if (devkit_game_work.pressed_buttons & 0x20) {
        town_state->counter = 0;
    }
    town_state->counter++;

    switch (town_state->state) {
    case 0:
        load_default_object_palette_8003F8A8(5);
        devkit_player_start_position.x.v = 0x05600000;
        devkit_player_start_position.y.v = 0x03E00000;
        devkit_player_start_position.z.v = 0;
        devkit_player_start_position.velocity_z.v = 0;
        devkit_player_start_position.velocity_y.v = 0;
        devkit_player_start_position.velocity_x.v = 0;
        initialize_global_player_object_8024A884();
        town_state->state = 1;
        /* fallthrough */
    case 1:
        if (town_state->panels[0]->panel.mode == 1) {
            town_state->counter = 0;
            town_state->timer = town_display_timing_table[town_state->area][town_state->index].delay;
            town_state->state = 2;
        }
        break;

    case 2:
    {
        u16 *controller_flags = &town_state->flags;

        devkit_player_record.facing = ANGLE_QUARTER_TURN;
        if (*controller_flags & 1) {
            town_state->flags &= ~1;
            town_state->index++;
            if (town_state->index >= 10) {
                town_state->state = 3;
                town_state->timer = 30;
                return;
            }
            town_state->timer = town_display_timing_table[town_state->area][town_state->index].delay;
            return;
        }

        town_state->timer--;
        if (town_state->timer <= 0) {
            town_state->flags |= 1;
            do {
                i = 2;
                for (; i >= 0; i--) {
                    town_state->panels[i]->panel.column = rand_80071494() % 3;
                }
            } while (town_state->panels[0]->panel.column == town_state->panels[1]->panel.column ||
                     town_state->panels[1]->panel.column == town_state->panels[2]->panel.column ||
                     town_state->panels[2]->panel.column == town_state->panels[0]->panel.column);
        }
        break;

    }

    case 3:
        if (town_state->flags & 4) {
            break;
        }
        town_state->timer--;
        if (town_state->timer > 0) {
            break;
        }
        value = 2;
        for (i = 2; i >= 0; i--) {
            actor = town_state->panels[i];
            actor->panel.timer = 0;
            actor->panel.mode = value;
        }
        func_8024A900();
        initialize_global_player_object_8024A884();
        town_state->timer = 20;
        town_state->state = 4;
        break;

    case 4:
        town_state->timer--;
        if (town_state->timer >= 0) {
            tint = &devkit_reference_tile_object.color;
            color = tint->c.b;
            color += (0x90 - color) >> 1;
            tint->c.b = color;
            tint->c.g = color;
            tint->c.r = color;

            for (i = 7; i >= 0; i--) {
                x = (((rand_80071494() & 0x3F) - 0x20) << 16) + town_motion_state.x.v;
                y = (((rand_80071494() & 0x3F) - 0x20) << 16) + town_motion_state.y.v;
                old_tako_create_tinted_particle(0x00F0F0F0, x, y, 0);
            }
        }
        if (town_state->flags & 2) {
            break;
        }
        if (town_state->timer > 0) {
            break;
        }
        town_state->flags |= 8;
        town_state->state = 5;
        break;

    case 5:
        func_8024A900();
        if (GAME_STATE->old_tako_best_score < town_state->score) {
            GAME_STATE->old_tako_best_score = town_state->score;
            set_resident_bit_80050BFC(0xAE4);
        } else {
            clear_resident_bit_80050BD8(0xAE4);
        }
        clear_alternate_texture_regions_8003F75C(2);
        devkit_reference_tile_object.color.word = COLOR_NEUTRAL;
        {
            u16 *flags = &NODE_HEADER(town_state)->flags;
            *flags |= NODE_REMOVE;
        }
        scene_object_flags |= 0x8000;
        break;
    }

    town_state->flags &= 0xFFF9;
}
