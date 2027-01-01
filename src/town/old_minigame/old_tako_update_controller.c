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
#include "engine/graphics.h"
#include "town/scene/motion.h"
#include "town/minigame/effect.h"

/* Runs the older tako game: calls its three targets by the timing table and keeps the best score. */
void old_tako_update_controller(TakoMinigameState *controller) {
    TakoChildNode *target_node;
    s32 i;
    s32 target_mode;
    s32 fade_shade;
    SpriteColor *tint;
    s32 x;
    s32 y;

    if (devkit_game_work.pressed_buttons & PAD_CIRCLE) {
        controller->press_ticks = 0;
    }
    controller->press_ticks++;

    switch (controller->state) {
    case TAKO_GAME_BEGIN:
        old_minigame_load_default_object_palette(5);
        devkit_player_start_position.x.v = WORLD_UNITS(1376);
        devkit_player_start_position.y.v = WORLD_UNITS(992);
        devkit_player_start_position.z.v = 0;
        devkit_player_start_position.velocity_z.v = 0;
        devkit_player_start_position.velocity_y.v = 0;
        devkit_player_start_position.velocity_x.v = 0;
        old_minigame_initialize_global_player_object();
        controller->state = TAKO_GAME_WAIT_TARGETS;
        /* fallthrough */
    case TAKO_GAME_WAIT_TARGETS:
        if (controller->targets[0]->body.state == TAKO_TARGET_READY) {
            controller->press_ticks = 0;
            controller->timer = old_tako_timing_table[controller->timing_pattern][controller->round].delay;
            controller->state = TAKO_GAME_ROUNDS;
        }
        break;

    case TAKO_GAME_ROUNDS: {
        u16 *controller_flags = &controller->flags;

        devkit_player_record.facing = ANGLE_QUARTER_TURN;
        if (*controller_flags & TAKO_GAME_THROW) {
            controller->flags &= ~TAKO_GAME_THROW;
            controller->round++;
            if (controller->round >= TAKO_ROUND_COUNT) {
                controller->state = TAKO_GAME_END;
                controller->timer = 30;
                return;
            }
            controller->timer = old_tako_timing_table[controller->timing_pattern][controller->round].delay;
            return;
        }

        controller->timer--;
        if (controller->timer <= 0) {
            controller->flags |= TAKO_GAME_THROW;
            do {
                i = 2;
                for (; i >= 0; i--) {
                    controller->targets[i]->body.throw_index = old_minigame_rand() % TAKO_THROWS_PER_ROUND;
                }
            } while (controller->targets[0]->body.throw_index == controller->targets[1]->body.throw_index ||
                     controller->targets[1]->body.throw_index == controller->targets[2]->body.throw_index ||
                     controller->targets[2]->body.throw_index == controller->targets[0]->body.throw_index);
        }
        break;
    }

    case TAKO_GAME_END:
        if (controller->flags & TAKO_GAME_SHOT_ALIVE) {
            break;
        }
        controller->timer--;
        if (controller->timer > 0) {
            break;
        }
        target_mode = TAKO_TARGET_WAIT;
        for (i = 2; i >= 0; i--) {
            target_node = controller->targets[i];
            target_node->body.timer = 0;
            target_node->body.state = target_mode;
        }
        old_minigame_stop_player_and_return_to_standing();
        old_minigame_initialize_global_player_object();
        controller->timer = 20;
        controller->state = TAKO_GAME_FADE;
        break;

    case TAKO_GAME_FADE:
        controller->timer--;
        if (controller->timer >= 0) {
            tint = &devkit_reference_tile_object.color;
            fade_shade = tint->c.b;
            fade_shade += (0x90 - fade_shade) >> 1;
            tint->c.b = fade_shade;
            tint->c.g = fade_shade;
            tint->c.r = fade_shade;

            for (i = 7; i >= 0; i--) {
                x = (((old_minigame_rand() & 0x3F) - 0x20) << 16) + town_motion_state.x.v;
                y = (((old_minigame_rand() & 0x3F) - 0x20) << 16) + town_motion_state.y.v;
                old_tako_create_tinted_particle(TAKO_RISING_PARTICLE_COLOR, x, y, 0);
            }
        }
        if (controller->flags & TAKO_GAME_TARGET_ALIVE) {
            break;
        }
        if (controller->timer > 0) {
            break;
        }
        controller->flags |= TAKO_GAME_OVER;
        controller->state = TAKO_GAME_RESULT;
        break;

    case TAKO_GAME_RESULT:
        old_minigame_stop_player_and_return_to_standing();
        if (GAME_STATE->old_tako_best_score < controller->score) {
            GAME_STATE->old_tako_best_score = controller->score;
            old_minigame_set_resident_bit(F_sbs42_pad12); /* a new best score */
        } else {
            old_minigame_clear_resident_bit(F_sbs42_pad12);
        }
        old_minigame_clear_alternate_texture_regions(TEXTURE_CLEAR_TAKO);
        devkit_reference_tile_object.color.word = COLOR_NEUTRAL;
        NODE_SET_REMOVE(controller);
        scene_object_flags |= OBJECT_REMOVE_PENDING;
        break;
    }

    controller->flags &= 0xFFFF & ~(TAKO_GAME_TARGET_ALIVE | TAKO_GAME_SHOT_ALIVE);
}
