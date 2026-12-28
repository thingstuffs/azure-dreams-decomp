/* The state two flag test reads the flags through the pointer controller_flags, which keeps the read after
 * the write to devkit_player_record.facing as in the original. */
#include "script_symbols.h"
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
#include "script_symbols.h"
#include "shared/object_flags.h"
#include "shared/pad_state.h"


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

    if (devkit_game_work.pressed_buttons & PAD_CIRCLE) {
        town_state->press_ticks = 0;
    }
    town_state->press_ticks++;

    switch (town_state->state) {
    case TAKO_GAME_BEGIN:
        load_default_object_palette_8003F8A8(5);
        devkit_player_start_position.x.v = WORLD_UNITS(0x560);
        devkit_player_start_position.y.v = WORLD_UNITS(0x3E0);
        devkit_player_start_position.z.v = 0;
        devkit_player_start_position.velocity_z.v = 0;
        devkit_player_start_position.velocity_y.v = 0;
        devkit_player_start_position.velocity_x.v = 0;
        initialize_global_player_object_8024A884();
        town_state->state = TAKO_GAME_WAIT_TARGETS;
        /* fallthrough */
    case TAKO_GAME_WAIT_TARGETS:
        if (town_state->targets[0]->panel.mode == TAKO_TARGET_READY) {
            town_state->press_ticks = 0;
            town_state->timer = old_tako_timing_table[town_state->timing_pattern][town_state->round].delay;
            town_state->state = TAKO_GAME_ROUNDS;
        }
        break;

    case TAKO_GAME_ROUNDS:
    {
        u16 *controller_flags = &town_state->flags;

        devkit_player_record.facing = ANGLE_QUARTER_TURN;
        if (*controller_flags & TAKO_GAME_THROW) {
            town_state->flags &= ~TAKO_GAME_THROW;
            town_state->round++;
            if (town_state->round >= 10) {
                town_state->state = TAKO_GAME_END;
                town_state->timer = 30;
                return;
            }
            town_state->timer = old_tako_timing_table[town_state->timing_pattern][town_state->round].delay;
            return;
        }

        town_state->timer--;
        if (town_state->timer <= 0) {
            town_state->flags |= TAKO_GAME_THROW;
            do {
                i = 2;
                for (; i >= 0; i--) {
                    town_state->targets[i]->panel.column = rand_80071494() % 3;
                }
            } while (town_state->targets[0]->panel.column == town_state->targets[1]->panel.column ||
                     town_state->targets[1]->panel.column == town_state->targets[2]->panel.column ||
                     town_state->targets[2]->panel.column == town_state->targets[0]->panel.column);
        }
        break;

    }

    case TAKO_GAME_END:
        if (town_state->flags & TAKO_GAME_SHOT_ALIVE) {
            break;
        }
        town_state->timer--;
        if (town_state->timer > 0) {
            break;
        }
        value = 2;
        for (i = 2; i >= 0; i--) {
            actor = town_state->targets[i];
            actor->panel.timer = 0;
            actor->panel.mode = value;
        }
        func_8024A900();
        initialize_global_player_object_8024A884();
        town_state->timer = 20;
        town_state->state = TAKO_GAME_FADE;
        break;

    case TAKO_GAME_FADE:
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
        if (town_state->flags & TAKO_GAME_TARGET_ALIVE) {
            break;
        }
        if (town_state->timer > 0) {
            break;
        }
        town_state->flags |= TAKO_GAME_OVER;
        town_state->state = TAKO_GAME_RESULT;
        break;

    case TAKO_GAME_RESULT:
        func_8024A900();
        if (GAME_STATE->old_tako_best_score < town_state->score) {
            GAME_STATE->old_tako_best_score = town_state->score;
            set_resident_bit_80050BFC(F_sbs42_pad12); /* a new best score */
        } else {
            clear_resident_bit_80050BD8(F_sbs42_pad12);
        }
        clear_alternate_texture_regions_8003F75C(2);
        devkit_reference_tile_object.color.word = COLOR_NEUTRAL;
        {
            u16 *flags = &NODE_HEADER(town_state)->flags;
            *flags |= NODE_REMOVE;
        }
        scene_object_flags |= OBJECT_REMOVE_PENDING;
        break;
    }

    town_state->flags &= 0xFFFF & ~(TAKO_GAME_TARGET_ALIVE | TAKO_GAME_SHOT_ALIVE);
}
