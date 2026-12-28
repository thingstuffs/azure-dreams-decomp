#include "town/player.h"
#include "town/player/record.h"
#include "shared/game_state.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "town/minigame.h"
#include "shared/town_handler_entries.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/dungeon_projectile_views.h"

#include "town/minigame/pickup_data.h"
#include "town/minigame/position.h"
#include "engine/node.h"
#include "engine/script.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "town/data.h"

#include "town/player/initialize_scene_for_mode.h"

#include "town/shop/display_objects.h"
#include "town/shop/object.h"
#include "town/minigame/effect.h"
#include "town/player/state.h"
#include "shared/pad_state.h"
#include "town/scene/animation.h"

/* Updates the betting game, handling input, animation, payouts, and refunds. */
void update_wheel_betting_round(BettingGame *game)
{
    GameWork *controls;
    TownPlayerRecord *primitive;
    BettingWheel *child;
    BettingPayout payout;
    s32 state;

    controls = &g_game_work;
    child = NODE_BODY(game->center);
    state = game->state;
    primitive = &town_player_record;
    switch (state) {

    case WHEEL_RESET:
    {
        ObjectNodeHeader *object;
        SpriteFrameState *object_child;
        BettingSign *sign;
        s32 column;
        s32 grid_origin_x;
        u16 flags;
        BettingCoin *coin;
        flags = game->flags;
        camera_height_mode[0] = 1;
        game->selection = WHEEL_NO_FIELD;
        game->bet_units = 0;
        game->bet = 0;
        flags &= ~WHEEL_ROUND_OVER;
        game->flags = flags;
        return_town_player_to_standing();
        SD_Call(0x700);
        game->state = WHEEL_CHOOSE;
        game->flags &= ~WHEEL_BET_COUNTED;
        grid_origin_x = 0x05200000;

        payout.coin.state = WHEEL_COIN_SHOW_COUNT;
        payout.coin.game = game;
        payout.coin.kind = 2;
        do {
            payout.coin.stack_index = 9;
            coin = &payout.coin;
            do {
                {
                    s32 row_depth;
                    s32 grid_x;
                    grid_x = payout.coin.kind;
                    row_depth = 0x03E00000;
                    payout.position.y.v = row_depth;
                    payout.position.velocity_x.v = payout.position.velocity_y.v =
                        payout.position.velocity_z.v = 0;
                    payout.position.x.v = grid_origin_x - (grid_x << 22);
                    payout.position.z.v = -(payout.coin.stack_index << 19);
                    create_bouncing_pickup(coin, &payout.position);
                }
                if (--payout.coin.stack_index < 0)
                    break;
                coin = &payout.coin;
            } while (1);
        } while (--payout.coin.kind >= 0);

        for (column = 2; column >= 0; column--) {
            object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
            if (object != 0) {
                object_child = object->sprite;
                object->update_callback = animate_wheel_sign;
                sign = NODE_BODY(object);
                register_node(object, project_sprite_chain);
                object->position->x.v =
                    (column << 23) + 0x04600000;
                object->position->y.v = WORLD_UNITS(0x360);
                object->position->z.v = WORLD_UNITS(-0x200);
                object_child->scale_x =
                    object_child->scale_y = ONE;
                object_child->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                object_child->source = betting_column_sprite_sources[column];
                object_child->frame_index = 0;
                object_child->frame_ticks = 0;
                object_child->color.word = COLOR_NEUTRAL;
                sign->game = game;
            }
        }
        break;
    }

    case WHEEL_CHOOSE:
    {
        ObjectPosition *motion;
        ObjectNodeHeader *display_object;
        s32 payout_scale;
        if (game->selection == WHEEL_NO_FIELD) {
            break;
        }
        SD_Call(AUDIO_PLACE_BET);
        display_object = create_floating_number_widget(0, -80, 64);
        payout_scale = 6 / (game->selection + 1);
        betting_display_object = display_object;
        game->odds = payout_scale;
        if (is_runtime_script_or_map_change_pending() == 0) {
            motion = &view_reference_entity;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            primitive->facing = 0;
            set_player_direction_frames(standing_direction_frames);
            primitive->action_callback = invoke_object_state_callback;
            primitive->sub_callback = apply_gravity_and_clamp_to_nonpositive_height;
        }
        child->phase = WHEEL_SPIN_SPEEDS_UP;
        child->phase_value = 16;
        child->stop_ticks = 20;
        game->timer = 5;
        game->state = WHEEL_BET;
        break;
    }

    case WHEEL_BET:
    {
        s32 pressed_buttons;
        if ((controls->buttons & (PAD_UP | PAD_DOWN)) != 0) {
            if (game->timer-- < 0) {
                game->timer = 0;
            }
        } else {
            game->timer = 5;
        }
        if (((controls->pressed_buttons & PAD_UP) != 0 || ((controls->buttons & PAD_UP) != 0 && game->timer <= 0))
            && game->bet < 10000 && GAME_STATE->town_money >= 100) {
            SD_Call(AUDIO_CURSOR_MOVE);
            GAME_STATE->town_money -= 100;
            game->bet += 100;
        } else {
            if ((controls->pressed_buttons & PAD_DOWN) != 0 || ((controls->buttons & PAD_DOWN) != 0 && game->timer <= 0)) {
                if (game->bet >= 100) {
                    SD_Call(AUDIO_CURSOR_MOVE);
                    GAME_STATE->town_money += 100;
                    game->bet -= 100;
                }
            }
        }
        game->bet_units = game->bet / 100;
        if (game->bet_units != 0) {
            pressed_buttons = controls->pressed_buttons;
        } else {
            pressed_buttons = controls->pressed_buttons;
        }
        if ((pressed_buttons & PAD_CROSS) != 0) {
            if (game->bet > 0) {
                game->state = WHEEL_TWIRL;
                game->timer = 9;
                view_reference_entity.velocity_z.v = WORLD_UNITS(-36);
                break;
            }
            break;
        }
        if ((pressed_buttons & PAD_CIRCLE) == 0) {
            break;
        }
        if (child->phase != WHEEL_SPIN_STANDS) {
            child->phase = WHEEL_SPIN_PICK_SECTOR;
        }
        game->state = WHEEL_GIVE_BACK;
        break;
    }

    case WHEEL_TWIRL:
    {
        ObjectPosition *motion;
        s16 *timer_ptr;
        ObjectPosition *motion_words;
        s32 x_speed;
        s32 current_y;
        s32 target_y;
        timer_ptr = &game->timer;
        primitive->facing = (primitive->facing + ANGLE_STEP) & ANGLE_MASK;
        if (--*timer_ptr <= 0) {
            *timer_ptr = 10;
            motion = &view_reference_entity;
            motion_words = motion;
            target_y = 0x02A00000;
            x_speed = (0x03600000 - motion_words->x.v) / game->timer;
            current_y = motion_words->y.v;
            motion_words->velocity_x.v = x_speed;
            motion_words->velocity_y.v = (target_y - current_y) / game->timer;
            game->state = WHEEL_TWIRL_ACROSS;
        }
        break;
    }

    case WHEEL_TWIRL_ACROSS:
    {
        primitive->facing = (primitive->facing + ANGLE_STEP) & ANGLE_MASK;
        game->timer--;
        if (game->timer <= 0) {
            view_reference_entity.x.v = WORLD_UNITS(0x360);
            view_reference_entity.y.v = WORLD_UNITS(0x2A0);
            view_reference_entity.velocity_x.v = view_reference_entity.velocity_y.v = 0;
            view_reference_entity.velocity_z.v = WORLD_UNITS(24);
            game->state = WHEEL_TWIRL_LAND;
        }
        break;
    }

    case WHEEL_TWIRL_LAND:
    {
        ObjectPosition *motion;
        s32 angle;
        motion = &view_reference_entity;
        angle = ((u16)primitive->facing + ANGLE_STEP) & ANGLE_MASK;
        primitive->facing = angle;
        if (motion->z.v < (s32)0xFF000000 || angle != 0) {
            break;
        }
        motion->z.v = WORLD_UNITS(-0x100);
        game->state = WHEEL_READY;
        start_player_standing(primitive, motion, &reference_tile_object);
        stop_scene_player_and_defer_action_setup();
        break;
    }

    case WHEEL_READY:
    {
        ObjectPosition *motion;
        if ((controls->pressed_buttons & PAD_CROSS) == 0 ||
            child->phase != WHEEL_SPIN_EVEN) {
            break;
        }
        SD_Call(AUDIO_JUMP);
        set_player_direction_frames(expiring_movement_direction_frames);
        motion = &view_reference_entity;
        motion->velocity_y.v = WORLD_UNITS(9) / 2;
        motion->velocity_z.v = WORLD_UNITS(-12);
        game->frame = 0;
        game->state = WHEEL_RUN_UP;
        break;
    }

    case WHEEL_RUN_UP:
    {
        ObjectPosition *motion;
        s32 old_count;
        s32 z_speed_limit;
        s32 frame_index;
        z_speed_limit = 0x9FFFF;
        motion = &view_reference_entity;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (motion->velocity_z.v <= z_speed_limit) {
            motion->velocity_z.v += WORLD_UNITS(2);
        }
        old_count = game->frame++;
        frame_index = old_count;
        switch (frame_index) {

        case 0:
            set_player_direction_frames(target_move_direction_frames);
            break;
        case 5:
            set_player_direction_frames(action_object_direction_frames);
            break;
        case 20:
            SD_Call(0x508);
            {
                s32 y_speed = 0x18000;
                u8 **animation = standing_direction_frames;
                ObjectPosition *child_motion;
                child_motion = &view_reference_entity;
                child_motion->velocity_z.v = WORLD_UNITS(-12);
                child_motion->velocity_y.v = y_speed;
                set_player_direction_frames(animation);
            }
            break;
        case 25:
        case 41:
        case 53:
            set_player_direction_frames(action_object_direction_frames);
            break;
        case 21:
        case 37:
        case 49:
        case 62:
            set_player_direction_frames(target_move_direction_frames);
            break;
        case 36:
            SD_Call(0x508);
            {
                u8 **animation = standing_direction_frames;
                ObjectPosition *child_motion;
                child_motion = &view_reference_entity;
                child_motion->velocity_z.v = WORLD_UNITS(-8);
                child_motion->velocity_y.v = WORLD_UNITS(2);
                set_player_direction_frames(animation);
            }
            break;
        case 48:
            SD_Call(0x508);
            view_reference_entity.velocity_z.v = WORLD_UNITS(-4);
            set_player_direction_frames(standing_direction_frames);
            break;
        case 61:
            SD_Call(0x508);
            view_reference_entity.velocity_z.v = WORLD_UNITS(-7) / 2;
            set_player_direction_frames(standing_direction_frames);

        }

        if (child->phase != WHEEL_SPIN_PICK_SECTOR) {
            break;
        }
        {
            u8 **animation = standing_direction_frames;
            ObjectPosition *child_motion;
            child_motion = &view_reference_entity;
            child_motion->velocity_z.v = WORLD_UNITS(-5);
            child_motion->velocity_y.v = 0;
            child_motion->z.v = WORLD_UNITS(-64);
            set_player_direction_frames(animation);
        }
        game->frame = 0;
        game->state = WHEEL_HOP;
        break;
    }

    case WHEEL_HOP:
    {
        ObjectPosition *motion;
        ObjectPosition *motion_words;
        s32 old_count;
        s32 frame_index;

        motion = &view_reference_entity;
        motion_words = motion;
        motion_words->z.v += motion_words->velocity_z.v;
        motion_words->velocity_z.v += WORLD_UNITS(1);
        old_count = (u16)game->frame;
        game->frame = old_count + 1;
        frame_index = (s16)old_count;
        switch (frame_index) {

        case 0:
        case 11:
        case 19:
            set_player_direction_frames(target_move_direction_frames);
            break;
        case 5:
            set_player_direction_frames(action_object_direction_frames);
            break;
        case 10:
            SD_Call(0x508);
            view_reference_entity.velocity_z.v = WORLD_UNITS(-4);
            set_player_direction_frames(standing_direction_frames);
            break;
        case 18:
            SD_Call(0x508);
            view_reference_entity.velocity_z.v = WORLD_UNITS(-3);
        /* fallthrough */
        case 26:
            set_player_direction_frames(standing_direction_frames);
            break;
        }

        if (game->frame != 28) {
            break;
        }
        {
            u8 **animation = standing_direction_frames;
            ObjectPosition *child_motion;
            child->phase = WHEEL_SPIN_SLOWS_DOWN;
            child_motion = &view_reference_entity;
            child_motion->velocity_z.v = 0;
            child_motion->z.v = WORLD_UNITS(-64);
            set_player_direction_frames(animation);
        }
        game->frame = 3;
        game->state = WHEEL_RIDE;
        break;
    }

    case WHEEL_RIDE:
    {
        s32 orbit_component;
        ObjectPosition *motion;
        ObjectPosition *motion_words;
        s16 *timer_ptr;
        orbit_component = game->timer;
        orbit_component = rsin(0x1000 - orbit_component);
        motion = &view_reference_entity;
        motion_words = motion;
        motion_words->x.v = ((orbit_component * 5) << 9) + 0x03600000;
        timer_ptr = &game->timer;
        orbit_component = rcos(0x1000 - *timer_ptr);
        motion_words->y.v = ((orbit_component * 5) << 9) + 0x03600000;
        if (--game->frame == 0) {
            set_player_direction_frames(button_transition_direction_frames);
        }
        if (child->phase != WHEEL_SPIN_STANDS) {
            break;
        }
        if (game->selection == game->result) {
            child->phase = WHEEL_SPIN_WON_BEGIN;
            game->timer = 30;
            game->state = WHEEL_COUNT;
        } else {
            game->bet = 0;
            game->state = WHEEL_GIVE_BACK;
        }
        break;
    }

    case WHEEL_COUNT:
    {
        s32 particle_index;
        s32 origin_xy;
        s32 angle;
        s32 payout_tens;
        s32 payout_hundreds;
        s16 hundreds_digit;
        s16 tens_digit;
        s16 ones_digit;
        s32 digit_sum;
        s32 random_value;
        s32 digit_count;
        u16 digit_count_raw;
        s32 digit_index;
        game->bet_units -= 2;
        if (game->bet_units < 0) {
            return_town_player_to_standing();
            game->bet_units = 0;
            game->flags |= WHEEL_BET_COUNTED;
        }
        game->timer--;
        if (game->timer > 0 || (game->flags & WHEEL_BET_COUNTED) == 0) {
            break;
        }

        particle_index = (game->bet * game->odds) / 100;
        game->timer = 0xF0;
        payout_tens = particle_index / 10;
        ones_digit = particle_index % 10;
        payout.remaining[0] = ones_digit;
        digit_sum = ones_digit;
        payout_hundreds = payout_tens / 10;
        tens_digit = payout_tens % 10;
        payout.remaining[1] = tens_digit;
        digit_sum += tens_digit;
        hundreds_digit = payout_hundreds % 10;
        digit_sum += hundreds_digit;
        payout.remaining[2] = hundreds_digit;
        if (digit_sum < 10) {
            if (hundreds_digit > 0) {
                digit_sum += 9;
                payout.remaining[2] = hundreds_digit - 1;
                payout.remaining[1] = tens_digit + 10;
            } else if (tens_digit > 0) {
                digit_sum += 9;
                payout.remaining[1] = tens_digit - 1;
                payout.remaining[0] = ones_digit + 10;
            }
        }
        game->flags &= ~WHEEL_BET_COUNTED;
        payout.coin.state = WHEEL_COIN_SET_FRAMES;
        payout.coin.game = game;
        payout.coin.scene.active = 0;
        payout.coin.timer = 8;
        particle_index = 0;
        while (particle_index < digit_sum) {
            do {
                random_value = rand();
                payout.coin.kind = random_value % 3;
                digit_index = payout.coin.kind;
                digit_count = payout.remaining[digit_index];
                digit_count_raw = payout.remaining[digit_index];
            } while (digit_count <= 0);
            /* BYTES: the loop that runs once keeps these statements in the original order; without it they change order. */
            do {
                payout.remaining[digit_index] = digit_count_raw - 1;
            } while (0);
            origin_xy = 0x03600000;
            angle = (particle_index << 12) / digit_sum;
            payout.position.x.v = origin_xy;
            payout.position.y.v = origin_xy;
            payout.position.z.v = WORLD_UNITS(-128);
            payout.position.velocity_x.v = (rsin(angle) * 5) << 6;
            payout.position.velocity_y.v = (rcos(angle) * 5) << 6;
            payout.position.velocity_z.v = WORLD_UNITS(-8);
            create_bouncing_pickup(&payout.coin, &payout.position);
            particle_index++;
        }
        game->state = WHEEL_PAY_OUT;
        break;
    }

    case WHEEL_PAY_OUT:
    {
        game->timer--;
        if (game->timer > 0) {
            break;
        }
        set_advance_inner_value_callback(betting_display_object);
        game->state = WHEEL_RESET;
        game->flags |= WHEEL_ROUND_OVER;
        break;
    }

    case WHEEL_GIVE_BACK:
    {
        s32 money;
        if (game->bet != 0) {
            money = GAME_STATE->town_money;
            if (game->bet_units < 2) {
                GAME_STATE->town_money = money + 100;
            } else {
                GAME_STATE->town_money = money + 200;
            }
        }
        game->bet_units -= 2;
        if (game->bet_units > 0) {
            break;
        }
        set_advance_inner_value_callback(betting_display_object);
        game->bet_units = 0;
        game->state = WHEEL_RESET;
        game->flags |= WHEEL_ROUND_OVER | WHEEL_BET_COUNTED;
        start_player_standing(primitive, &view_reference_entity, &reference_tile_object);
    }
    }

    game->flags &= ~WHEEL_CHOICE_MADE;
}
