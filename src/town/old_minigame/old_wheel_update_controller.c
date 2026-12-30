#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/animation.h"
#include "town/scene/collection.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "town/scene/effect.h"
#include "town/devkit/old_minigame_imports.h"


#include "town/scene/value_total_data.h"
#include "shared/direction.h"
#include "shared/pad_state.h"
#include "shared/audio_commands.h"

/* Runs the older casino wheel game: the bet and the spin, coins thrown out on a win, and a cancelled bet credited
 * back. */
void old_wheel_update_controller(BettingGame *game) {
    BettingPayout payout;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */
    s16 hundreds;
    s16 tens;
    s16 ones;
    void **sprite_entry;
    s32 column_offset;
    ObjectNodeHeader *number_widget;
    s32 odds;
    s32 coin_angle;
    s32 sprite_scale;
    s32 coin_count;
    s32 sprite_index;
    s32 payout_or_index;
    u16 rotation;
    u16 initial_flags;
    DevkitGameWork *input;
    TownPlayerRecord *player;
    SpriteFrameState *sprite_data;
    BettingWheel *wheel;
    ObjectNodeHeader *sign_node;
    BettingSign *sign;

    input = &devkit_game_work;
    player = &devkit_player_record;
    wheel = NODE_BODY(game->center);
    switch (game->state) {
    case WHEEL_RESET:
        initial_flags = game->flags;
        devkit_camera_height_mode[0] = 1;
        game->selection = WHEEL_NO_FIELD;
        game->bet_units = 0;
        game->bet = 0;
        game->flags = initial_flags & (0xFFFF & ~WHEEL_ROUND_OVER);
        old_minigame_return_town_player_to_standing();
        old_minigame_SD_Call(AUDIO_WHEEL_CHOOSE);
        game->state = WHEEL_CHOOSE;
        game->flags &= (0xFFFF & ~WHEEL_BET_COUNTED);
        payout.coin.state = WHEEL_COIN_SHOW_COUNT;
        payout.coin.game = game;
        payout.coin.kind = WHEEL_COIN_HUNDREDS;
        do {
            payout.coin.stack_index = 9;
            do {
                payout.position.y.v = WORLD_UNITS(0x3E0);
                payout.position.velocity_x.v = payout.position.velocity_y.v
                    = payout.position.velocity_z.v = 0;
                column_offset = payout.coin.kind << 0x16;
                payout.position.x.v = WORLD_UNITS(0x520) - column_offset;
                payout.position.z.v = -(payout.coin.stack_index << 0x13);
                old_wheel_create_bouncing_pickup(&payout.coin, &payout.position);
            } while (--payout.coin.stack_index >= 0);
        } while (--payout.coin.kind >= WHEEL_COIN_ONES);
        sprite_index = 2;
        sprite_scale = ONE;
        sprite_entry = betting_game_score_sprite_sources_end;
        do {
            sign_node = old_minigame_allocate_list_node(NODE_WITH_ANIMATION, &old_minigame_node_list);
            if (sign_node != NULL) {
                sprite_data = sign_node->sprite;
                sign_node->update_callback = old_wheel_update_hovering_sprite;
                old_minigame_register_node(sign_node, old_minigame_project_sprite_chain);
                sign_node->position->x.v = (sprite_index << 0x17) + 0x04600000;
                sign_node->position->y.v = WORLD_UNITS(0x360);
                sign_node->position->z.v = WORLD_UNITS(-0x200);
                sprite_data->scale_y = sprite_scale;
                sprite_data->scale_x = sprite_scale;
                sprite_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite_data->source = *sprite_entry;
                sprite_data->frame_index = 0;
                sprite_data->frame_ticks = 0;
                sprite_data->color.word = COLOR_NEUTRAL;
                sign = NODE_BODY(sign_node);
                sign->game = game;
            }
            sprite_index--;
            sprite_entry--;
        } while (sprite_index >= 0);
        break;
    case WHEEL_CHOOSE:
        if (game->selection != WHEEL_NO_FIELD) {
            number_widget = old_minigame_create_floating_number_widget(0, -0x50, 0x40);
            odds = WHEEL_SECTORS_PER_HALF / (game->selection + 1);
            betting_round_handle[0] = number_widget;
            game->odds = odds;
            if (old_minigame_is_runtime_script_or_map_change_pending(odds) == 0) {
                town_motion_state.velocity_x.v = town_motion_state.velocity_y.v = town_motion_state.velocity_z.v = 0;
                player->facing = 0;
                old_minigame_set_player_direction_frames(devkit_standing_direction_frames);
                player->action_callback = old_minigame_invoke_object_state_callback;
                player->sub_callback = apply_gravity_and_clamp_to_nonpositive_z;
            }
            wheel->phase = WHEEL_SPIN_SPEEDS_UP;
            wheel->phase_value = 0x10;
            wheel->stop_ticks = 0x14;
            game->timer = 5;
            game->state = WHEEL_BET;
        }
        break;
    case WHEEL_BET:
        if (input->buttons & (PAD_UP | PAD_DOWN)) {
            if (game->timer-- < 0) {
                game->timer = 0;
            }
        } else {
            game->timer = 5;
        }
        if (((input->pressed_buttons & PAD_UP) || ((input->buttons & PAD_UP) && (game->timer <= 0)))
            && (game->bet <= 0x1869F) && (scene_value_total >= OLD_WHEEL_BET_UNIT)) {
            scene_value_total_base_alias[1] = scene_value_total - OLD_WHEEL_BET_UNIT;
            game->bet += OLD_WHEEL_BET_UNIT;
        } else if (((input->pressed_buttons & PAD_DOWN) || ((input->buttons & PAD_DOWN) && (game->timer <= 0)))
            && (game->bet >= OLD_WHEEL_BET_UNIT)) {
            scene_value_total_base_alias[1] = scene_value_total + OLD_WHEEL_BET_UNIT;
            game->bet -= OLD_WHEEL_BET_UNIT;
        }
        game->bet_units = game->bet / OLD_WHEEL_BET_UNIT;
        if (input->pressed_buttons & PAD_CIRCLE) {
            if (game->bet > 0) {
                game->state = WHEEL_TWIRL;
                game->timer = 9;
                town_motion_state.velocity_z.v = WORLD_UNITS(-36);
            }
        } else if (input->pressed_buttons & PAD_CROSS) {
            if (wheel->phase != WHEEL_SPIN_STANDS) {
                wheel->phase = WHEEL_SPIN_PICK_SECTOR;
            }
            game->state = WHEEL_GIVE_BACK;
            old_minigame_start_player_standing(player, &town_motion_state, &devkit_reference_tile_object);
        }
        break;
    case WHEEL_TWIRL:
        player->facing = (player->facing + ANGLE_STEP) & ANGLE_MASK;
        if (--game->timer <= 0) {
            game->timer = 0xA;
            town_motion_state.velocity_x.v = (WORLD_UNITS(0x360) - town_motion_state.x.v) / game->timer;
            town_motion_state.velocity_y.v = (WORLD_UNITS(0x2A0) - town_motion_state.y.v) / game->timer;
            game->state = WHEEL_TWIRL_ACROSS;
        }
        break;
    case WHEEL_TWIRL_ACROSS:
        player->facing = (player->facing + ANGLE_STEP) & ANGLE_MASK;
        if (--game->timer <= 0) {
            town_motion_state.x.v = WORLD_UNITS(0x360);
            town_motion_state.y.v = WORLD_UNITS(0x2A0);
            town_motion_state.velocity_z.v = WORLD_UNITS(24);
            town_motion_state.velocity_x.v = town_motion_state.velocity_y.v = 0;
            game->state = WHEEL_TWIRL_LAND;
        }
        break;
    case WHEEL_TWIRL_LAND:
    {
        s32 landing_z;
        s32 *position_z;
        position_z = &town_motion_state.z.v;
        landing_z = -0x1000000;
        rotation = (player->facing + ANGLE_STEP) & ANGLE_MASK;
        player->facing = rotation;
        if ((*position_z >= landing_z) && (rotation == 0)) {
            *position_z = landing_z;
            game->state = WHEEL_READY;
            old_minigame_start_player_standing(player, &town_motion_state, &devkit_reference_tile_object);
            old_minigame_stop_scene_player_and_defer_action_setup();
        }
        break;
    }
    case WHEEL_READY:
        if ((input->pressed_buttons & PAD_CIRCLE) && (wheel->phase == WHEEL_SPIN_EVEN)) {
            old_minigame_set_player_direction_frames(devkit_expiring_movement_direction_frames);
            town_motion_state.velocity_y.v = WORLD_UNITS(9) / 2;
            town_motion_state.velocity_z.v = WORLD_UNITS(-12);
            game->frame = 0;
            game->state = WHEEL_RUN_UP;
        }
        break;
    case WHEEL_RUN_UP:
        town_motion_state.y.v += town_motion_state.velocity_y.v;
        town_motion_state.z.v += town_motion_state.velocity_z.v;
        if (town_motion_state.velocity_z.v <= 0x9FFFF) {
            town_motion_state.velocity_z.v += WORLD_UNITS(2);
        }
        switch (game->frame++) {
        case 0x0:
            old_minigame_set_player_direction_frames(devkit_target_move_direction_frames);
            break;
        case 0x5:
            old_minigame_set_player_direction_frames(devkit_action_object_direction_frames);
            break;
        case 0x14:
            town_motion_state.velocity_z.v = WORLD_UNITS(-12);
            town_motion_state.velocity_y.v = WORLD_UNITS(3) / 2;
            old_minigame_set_player_direction_frames(devkit_standing_direction_frames);
            break;
        case 0x19:
        case 0x29:
        case 0x35:
            old_minigame_set_player_direction_frames(devkit_action_object_direction_frames);
            break;
        case 0x15:
        case 0x25:
        case 0x31:
        case 0x3E:
            old_minigame_set_player_direction_frames(devkit_target_move_direction_frames);
            break;
        case 0x24:
            town_motion_state.velocity_z.v = WORLD_UNITS(-8);
            town_motion_state.velocity_y.v = WORLD_UNITS(2);
            old_minigame_set_player_direction_frames(devkit_standing_direction_frames);
            break;
        case 0x30:
            town_motion_state.velocity_z.v = WORLD_UNITS(-4);
            old_minigame_set_player_direction_frames(devkit_standing_direction_frames);
            break;
        case 0x3D:
            town_motion_state.velocity_z.v = WORLD_UNITS(-7) / 2;
            old_minigame_set_player_direction_frames(devkit_standing_direction_frames);
            break;
        }
        if (wheel->phase == WHEEL_SPIN_PICK_SECTOR) {
            town_motion_state.velocity_z.v = WORLD_UNITS(-5);
            town_motion_state.velocity_y.v = 0;
            town_motion_state.z.v = WORLD_UNITS(-64);
            old_minigame_set_player_direction_frames(devkit_standing_direction_frames);
            game->frame = 0;
            game->state = WHEEL_HOP;
        }
        break;
    case WHEEL_HOP:
        town_motion_state.z.v += town_motion_state.velocity_z.v;
        town_motion_state.velocity_z.v += WORLD_UNITS(1);
        switch (game->frame++) {
        case 0:
        case 11:
        case 19:
            old_minigame_set_player_direction_frames(devkit_target_move_direction_frames);
            break;
        case 5:
            old_minigame_set_player_direction_frames(devkit_action_object_direction_frames);
            break;
        case 10:
            town_motion_state.velocity_z.v = WORLD_UNITS(-4);
            old_minigame_set_player_direction_frames(devkit_standing_direction_frames);
            break;
        case 18:
            town_motion_state.velocity_z.v = WORLD_UNITS(-3);
        /* fallthrough */
        case 26:
            old_minigame_set_player_direction_frames(devkit_standing_direction_frames);
            break;
        }
        if (game->frame == 0x1C) {
            wheel->phase = WHEEL_SPIN_SLOWS_DOWN;
            town_motion_state.velocity_z.v = 0;
            town_motion_state.z.v = WORLD_UNITS(-64);
            old_minigame_set_player_direction_frames(devkit_standing_direction_frames);
            game->frame = 3;
            game->state = WHEEL_RIDE;
        }
        break;
    case WHEEL_RIDE:
        town_motion_state.x.v = (old_minigame_rsin(ANGLE_FULL_TURN - game->timer) * 0xA00) + WORLD_UNITS(0x360);
        town_motion_state.y.v = (old_minigame_rcos(ANGLE_FULL_TURN - game->timer) * 0xA00) + WORLD_UNITS(0x360);
        if (--game->frame == 0) {
            old_minigame_set_player_direction_frames(devkit_button_transition_direction_frames);
        }
        if (wheel->phase == WHEEL_SPIN_STANDS) {
            old_minigame_return_town_player_to_standing();
            if (game->selection == game->result) {
                wheel->phase = WHEEL_SPIN_WON_BEGIN;
                game->timer = 0x1E;
                game->state = WHEEL_COUNT;
            } else {
                game->bet = 0;
                game->state = WHEEL_GIVE_BACK;
            }
        }
        break;
    case WHEEL_COUNT:
    {
        game->bet_units -= 2;
        if (game->bet_units < 0) {
            game->bet_units = 0;
            game->flags |= WHEEL_BET_COUNTED;
        }
        if ((--game->timer <= 0) && (game->flags & WHEEL_BET_COUNTED)) {
            game->timer = 0xF0;
            payout_or_index = game->bet * game->odds / OLD_WHEEL_BET_UNIT;
            ones = payout_or_index % 10;
            tens = (payout_or_index / 10) % 10;
            payout.remaining[WHEEL_COIN_ONES] = ones;
            payout.remaining[WHEEL_COIN_TENS] = tens;
            hundreds = ((payout_or_index / 10) / 10) % 10;
            coin_count = ones;
            coin_count += tens;
            coin_count += hundreds;
            payout.remaining[WHEEL_COIN_HUNDREDS] = hundreds;
            if (coin_count < 0xA) {
                if (hundreds > 0) {
                    coin_count += 9;
                    payout.remaining[WHEEL_COIN_HUNDREDS] = hundreds - 1;
                    payout.remaining[WHEEL_COIN_TENS] = tens + 0xA;
                } else if (tens > 0) {
                    coin_count += 9;
                    payout.remaining[WHEEL_COIN_TENS] = tens - 1;
                    payout.remaining[WHEEL_COIN_ONES] = ones + 0xA;
                }
            }
            payout_or_index = 0;
            game->flags &= 0xFFFF & ~WHEEL_BET_COUNTED;
            payout.coin.state = WHEEL_COIN_SET_FRAMES;
            payout.coin.game = game;
            payout.coin.scene.active = 0;
            payout.coin.timer = 8;
            if (coin_count > 0) {
                do {
                    for (;;) {
                        payout.coin.kind = old_minigame_rand() % WHEEL_COIN_KIND_COUNT;
                        if (payout.remaining[payout.coin.kind] > 0) {
                            payout.remaining[payout.coin.kind]--;
                            break;
                        }
                    }
                    payout.position.x.v = WORLD_UNITS(0x360);
                    coin_angle = (payout_or_index * ANGLE_FULL_TURN) / coin_count;
                    payout_or_index++;
                    payout.position.y.v = WORLD_UNITS(0x360);
                    payout.position.z.v = WORLD_UNITS(-128);
                    payout.position.velocity_x.v = old_minigame_rsin(coin_angle) * 0x140;
                    payout.position.velocity_y.v = old_minigame_rcos(coin_angle) * 0x140;
                    payout.position.velocity_z.v = WORLD_UNITS(-8);
                    old_wheel_create_bouncing_pickup(&payout.coin, &payout.position);
                } while (payout_or_index < coin_count);
            }
            game->state = WHEEL_PAY_OUT;
        }
        break;
    }
    case WHEEL_PAY_OUT:
        if (--game->timer <= 0) {
            old_minigame_set_advance_inner_value_callback(betting_round_handle[0]);
            game->state = WHEEL_RESET;
            game->flags |= WHEEL_ROUND_OVER;
        }
        break;
    case WHEEL_GIVE_BACK:
        if (game->bet != 0) {
            u32 *balance = &scene_value_total;
            scene_value_total_base_alias[1] = *balance + ((game->bet_units >= 2) ? 0x7D0 : OLD_WHEEL_BET_UNIT);
        }
        game->bet_units -= 2;
        if (game->bet_units <= 0) {
            old_minigame_set_advance_inner_value_callback(betting_round_handle[0]);
            game->bet_units = 0;
            game->state = WHEEL_RESET;
            game->flags |= WHEEL_ROUND_OVER | WHEEL_BET_COUNTED;
        }
        break;
    }
    game->flags &= 0xFFFF & ~WHEEL_CHOICE_MADE;
}
