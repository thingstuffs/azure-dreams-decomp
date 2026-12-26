#include "script_symbols.h"
#include "town/system.h"
#include "shared/minigame_body.h"
#include "town/player/record.h"
#include "town/minigame/keima.h"
#include "sdk/abs.h"
#include "common.h"
#include "town/minigame/payout_data.h"
#include "town/minigame/keima_selection_mask_data.h"
#include "shared/entity_objects.h"
#include "shared/object_node.h"
#include "slus.h"
#include "engine/runtime.h"
#include "town/person/effects.h"
#include "town/minigame.h"
#include "town/shop/object.h"

/* The record behind a minigame object node (node + 0x20) and the base record D_800834B8 (the node's record half).
 * A ball node's body is a KeimaPathActor; the base record is the town player body (TownPlayerRecord). */

/* The minigame state: four parallel pointer arrays (object 0 is the base record, 1..3 the balls) and the stage timers. */

s32 rcos();
s32 rand();
#include "town/shop/display_objects.h"
#include "shared/game_state.h"
#include "script_symbols.h"

/* Advance the race and its payout. The panel creator receives a fade record
 * here. Its owner points back to the race whose timer, flags and award
 * drive this update. */
void update_race_track_minigame(KeimaState *game) {
    KeimaFadeState dialog_args;
    s32 motion_mode;
    s32 x_or_distance;
    s32 one;
    s32 x_step;
    s32 other_x;
    s16 state;
    s32 pair_value;
    s32 transition_timer;
    s32 timer_bits;
    s32 phase_value;
    s32 scroll;
    s32 collision_value;
    s32 winning_mask;
    s32 shuffle_value;
    s32 y_step;
    s32 other_y;
    ObjectPosition *fall_position;
    ObjectPosition *drop_position;
    s32 initial_speed;
    s32 settle_timer_signed;
    ObjectNodeHeader *moving_object;
    s32 fall_random;
    s32 drop_random;
    s32 object_index;
    s32 partner_index;
    s32 bounce_x;
    s32 forward_y_gap;
    s32 other_speed_y;
    s32 other_forward_y_gap;
    u16 settle_timer;
    u16 effect_state;
    ObjectPosition *partner_position;
    ObjectPosition *object_position;
    KeimaPathActor *object_motion;
    ObjectPosition *object_velocity;
    ObjectPosition *partner_velocity;
    ObjectNodeHeader *init_object;
    ObjectNodeHeader *init_object_base;
    ObjectPosition *partner_xy;
    ObjectPosition *object_xy;
    ObjectNodeHeader *fall_object;
    TownPlayerRecord *base_object;
    ObjectPosition *init_position;

    state = game->stage;
    base_object = &scene_object_payload_alias;
    switch (state) {
    case KEIMA_RACE_LINE_UP:
        for (object_index = 3; object_index >= 0; object_index--) {
            game->times[object_index] = 0;
        }
        object_index = 2;
        motion_mode = KEIMA_RUNNER_SET_FRAMES;
        game->finishers[0] = game->finishers[1] = -1;
        game->rec[0] = &view_reference_entity;
        game->angle[0] = &base_object->facing;
        for (; object_index >= 0; object_index--) {
            init_object = &game->node[object_index]->header;
            game->rec[object_index + 1] = init_object->position;
            init_object_base = &game->node[object_index]->header;
            object_motion = NODE_BODY(init_object_base);
            object_motion->state = motion_mode;
            object_motion->speed = 0;
            object_motion->progress.checkpoint_index = 0;
            object_motion->progress.lap_count = 0;
            game->angle[object_index + 1] = &object_motion->facing;
        }
        base_object->state = KEIMA_PLAYER_STANDS;
        for (object_index = 3; object_index >= 0; object_index--) {
            game->rec[object_index]->x.v = WORLD_UNITS(0x1000);
            game->rec[object_index]->y.v = (object_index << 22) + 0x03E00000;
            init_position = game->rec[object_index];
            init_position->velocity_x.v = init_position->velocity_y.v = init_position->velocity_z.v = 0;
            init_position->z.v = 0;
            game->runner_zone[object_index] = 0;
        }
        game->stage++;
                        /* fallthrough */
    case KEIMA_RACE_WAIT:
        game->timer--;
        if ((s16)game->timer <= 0) {
            base_object->state = KEIMA_PLAYER_SETS_OFF;
            game->timer = 0x20;
            game->stage++;
            SD_Call(0x521);
        }
        break;
    case KEIMA_RACE_SET_OFF:
        if ((s16) game->timer == 0x10) {
            SD_Call(0x700);
            SD_Call(0x702);
            object_index = 2;
            phase_value = KEIMA_RUNNER_SET_VIEW;
            while (object_index >= 0) {
                fall_object = &game->node[object_index]->header;
                object_index -= 1;
                object_motion = NODE_BODY(fall_object);
                object_motion->state = phase_value;
            }
        }
        if ((s16) game->timer < 0x10) {
            object_index = 3;
            partner_index = -0x100000;
            while (object_index >= 0) {
                fall_position = game->rec[object_index];
                timer_bits = (s16)game->timer;
                pair_value = fall_position->x.v;
                timer_bits <<= 0x10;
                pair_value += partner_index;
                pair_value += timer_bits;
                fall_position->x.v = pair_value;
                fall_random = rand(fall_position);
                if (fall_random % 3 == 0) {
                    spawn_person_radial_effects(game->rec[object_index]);
                }
                object_index -= 1;
            }
        }
        game->timer--;
        if ((s16)game->timer <= 0) {
            s32 stage;

            base_object->state = KEIMA_PLAYER_GALLOPS;
            stage = game->stage;
                                     /* game->stage is read before the timer value is set, to match the original. */
            transition_timer = 0x10;
            game->timer = transition_timer;
            game->stage = stage + 1;
        }
        break;
    case KEIMA_RACE_GALLOP:
        for (object_index = 3; object_index >= 0; object_index--) {
            drop_position = game->rec[object_index];
            drop_position->x.v += WORLD_UNITS(-16);
            drop_random = rand();
            if (drop_random % 3 == 0) {
                spawn_person_radial_effects(game->rec[object_index]);
            }
        }
        game->timer--;
        if ((s16)game->timer <= 0) {
            s32 stage;

            base_object->state = KEIMA_PLAYER_RACES;
            object_index = 2;
            shuffle_value = KEIMA_RUNNER_RUN;
            initial_speed = 0xC0000;
            while (object_index >= 0) {
                object_motion = &game->node[object_index]->body;
                object_motion->path_index = object_index;
                object_index -= 1;
                object_motion->state = shuffle_value;
                object_motion->waypoint_index = 0;
                object_motion->speed = initial_speed;
            }
            for (object_index = 0xA; object_index >= 0; object_index--) {
                partner_index = rand() % 3;
                bounce_x = rand() % 3;
                shuffle_value = game->node[partner_index]->body.path_index;
                game->node[partner_index]->body.path_index = game->node[bounce_x]->body.path_index;
                game->node[bounce_x]->body.path_index = shuffle_value;
            }
            SD_Call(0x1702);
            stage = game->stage;
            game->stage = stage + 1;
        }
        break;
    case KEIMA_RACE_RACE:
        game->timer++;
        if (game->finishers[1] >= 0) {
            s32 stage;

            if (game->finishers[0] != 0) {
                clear_resident_bit(F_sbs10_pad23);
            } else {
                set_resident_bit(F_sbs10_pad23); /* runner 0 came in first */
            }
            object_index = game->finishers[0];
            if (game->finishers[1] < object_index) {
                game->finishers[0] = game->finishers[1];
                game->finishers[1] = object_index;
            }
            one = 1;
            collision_value = game->finishers[0];
            pair_value = game->finishers[1];
            winning_mask = keima_selection_mask;
            collision_value = one << collision_value;
            pair_value = one << pair_value;
            object_index = collision_value + pair_value;
            if (winning_mask != object_index) {
                keima_payout_remaining = 0;
            }
            game->timer = 0x40;
            game->result_scale = 0x400;
            game->result_angle_z = 0;
            dialog_args.x = 0x28;
            dialog_args.y = 0x58;
            dialog_args.width = 0xF0;
            dialog_args.height = 0x50;
            dialog_args.tpage_mode = 2;
            dialog_args.flags = one;
            dialog_args.color = 0;
            dialog_args.phase = 0;
            dialog_args.delay = 8;
            dialog_args.owner = game;
            func_80021120(&advance_timed_color_fade, &dialog_args);
            stage = game->stage;
            game->stage = stage + 1;
        }
        break;
    case KEIMA_RACE_RESULT_TURNS:
        transition_timer = game->result_angle_z;
        scroll = game->timer;
        transition_timer += 0x12C;
        scroll <<= 1;
        transition_timer += scroll;
        scroll = game->result_scale;
        game->result_angle_z = transition_timer;
        transition_timer = game->timer;
        scroll += 0x10;
        transition_timer -= 1;
        game->timer = transition_timer;
        transition_timer <<= 0x10;
        game->result_scale = scroll;
        if (transition_timer <= 0) {
            s32 stage;

            if (keima_selection_mask != 0) {
                race_track_payout_widget = create_floating_number_widget(0, -0x50, 0x40);
            }
            stage = game->stage;
                                     /* game->stage is read before the timer value is set, to match the original. */
            game->timer = 0x10;
            game->stage = stage + 1;
        }
        break;
    case KEIMA_RACE_RESULT_GROWS:
        scroll = 0x10;
        transition_timer = game->result_angle_z;
        phase_value = game->timer;
        transition_timer += 0x12C;
        scroll -= phase_value;
        scroll <<= 3;
        transition_timer -= scroll;
        game->result_angle_z = transition_timer;
        transition_timer = game->timer;
        scroll = game->result_scale;
        transition_timer -= 1;
        game->timer = transition_timer;
        transition_timer <<= 0x10;
        scroll += 0x15E;
        game->result_scale = scroll;
        if (transition_timer <= 0) {
            s32 stage;

            stage = game->stage;
                                     /* game->stage is read before the timer value is set, to match the original. */
            transition_timer = 0x21;
            game->timer = transition_timer;
            game->stage = stage + 1;
        }
        break;
    case KEIMA_RACE_RESULT_SETTLES:
        game->result_angle_z += 0xA0;
        settle_timer = --game->timer;
        settle_timer_signed = settle_timer << 0x10;
        game->result_scale += (0x1EDC - (s16) game->result_scale) >> 1;
        if (settle_timer_signed <= 0) {
            s32 stage;

            game->result_angle_z = 0;
            transition_timer = 0x10;
            game->timer = transition_timer;
            stage = game->stage++;
        }
        break;
    case KEIMA_RACE_RESULT_STANDS:
        transition_timer = 0x2001;
        scroll = (s16)game->result_scale;
        phase_value = game->timer;
        transition_timer -= scroll;
        transition_timer >>= 1;
        scroll = game->result_scale;
        phase_value -= 1;
        game->timer = phase_value;
        phase_value <<= 0x10;
        scroll += transition_timer;
        game->result_scale = scroll;
        if (phase_value <= 0) {
            s32 stage;

            if (keima_selection_mask != 0) {
                GAME_STATE->town_money += keima_payout_remaining;
                set_advance_inner_value_callback(race_track_payout_widget);
            }
            stage = game->stage;
                                     /* game->stage is read before the timer value is set, to match the original. */
            transition_timer = 0x8F;
            game->timer = transition_timer;
            game->stage = stage + 1;
        }
        break;
    case KEIMA_RACE_RESULT_STAYS:
        if ((s16) game->timer == 0x64) {
            SD_Call(0x702);
        }
        game->timer--;
        if ((s16)game->timer <= 0) {
            SD_Call(AUDIO_STOP_EFFECTS);
            game->timer = 0x1E;
            game->flags |= 0x8000;
            game->stage++;
        }
        break;
    case KEIMA_RACE_LEAVE:
        game->timer--;
        if ((s16)game->timer <= 0) {
            s32 stage;

            base_object->state = KEIMA_PLAYER_LEAVES;
            stage = game->stage;
            game->stage = stage + 1;
        }
        break;
    }
    if (game->stage >= KEIMA_RACE_RESULT_GROWS && game->stage <= KEIMA_RACE_RESULT_STANDS) {
        if (keima_payout_remaining >= 0x3E8) {
            keima_payout_remaining -= 0x3E8;
            GAME_STATE->town_money += 0x3E8;
        } else if (keima_payout_remaining >= 0x64) {
            keima_payout_remaining -= 0x64;
            GAME_STATE->town_money += 0x64;
        }
    }
    effect_state = game->stage;
    if (effect_state >= KEIMA_RACE_RESULT_TURNS && effect_state <= KEIMA_RACE_RESULT_STAYS) {
        object_index = (s16) effect_state < KEIMA_RACE_RESULT_STAYS;
        func_80023E6C(0x50, game->finishers[0], game, object_index);
        func_80023E6C(-0xF0, game->finishers[1], game, object_index);
        func_80023E6C(0xA0, 4, game, object_index);
        func_80023E6C(-0xA0, 4, game, object_index);
    }
    if ((s16)game->stage >= KEIMA_RACE_RACE) {
        for (object_index = 0; object_index < 3; object_index++) {
            for (partner_index = object_index + 1; partner_index < 4; partner_index++) {
                object_position = game->rec[object_index];
                partner_position = game->rec[partner_index];
                if (abs(object_position->z.w.i - partner_position->z.w.i) < 0x40) {
                    s32 near_x;
                    s32 near_y;
                    s32 far_y;

                    far_y = partner_position->y.w.i;
                    near_x = abs(object_position->x.w.i - partner_position->x.w.i);
                    near_y = abs(object_position->y.w.i - far_y);
                    near_x += near_y;
                    if (near_x < 0x38) {
                        pair_value = object_position->velocity_x.v;
                        collision_value = object_position->velocity_y.v;
                        pair_value = abs(pair_value);
                        collision_value = abs(collision_value);
                        pair_value += collision_value;
                        if (pair_value <= 0x3FFFF) {
                            x_step = rcos(*game->angle[object_index]);
                            game->rec[object_index]->velocity_x.v = x_step << 6;
                            other_x = rsin(*game->angle[object_index]);
                            game->rec[object_index]->velocity_y.v = other_x << 6;
                        }
                        object_velocity = game->rec[object_index];
                        partner_xy = game->rec[partner_index];
                        x_or_distance = object_velocity->x.w.i;
                        x_step = object_velocity->velocity_y.w.i;
                        other_x = partner_xy->x.w.i;
                        pair_value = object_velocity->y.w.i;
                        y_step = object_velocity->velocity_x.w.i;
                        other_y = partner_xy->y.w.i;
                        phase_value = x_or_distance + x_step;
                        phase_value -= other_x;
                        collision_value = phase_value;
                        collision_value = abs(collision_value);
                        forward_y_gap = (pair_value - y_step) - other_y;
                        forward_y_gap = abs(forward_y_gap);
                        bounce_x = collision_value + forward_y_gap;
                        x_or_distance -= x_step;
                        x_or_distance -= other_x;
                        x_or_distance = abs(x_or_distance);
                        pair_value += y_step;
                        pair_value -= other_y;
                        pair_value = abs(pair_value);
                        x_or_distance += pair_value;
                        if (x_or_distance < bounce_x) {
                            x_or_distance = -object_velocity->velocity_x.v;
                            bounce_x = object_velocity->velocity_y.v;
                        } else {
                            x_or_distance = object_velocity->velocity_x.v;
                            bounce_x = -object_velocity->velocity_y.v;
                        }
                        if (object_index == 0) {
                            base_object->impulse_x += bounce_x;
                            base_object->impulse_y += x_or_distance;
                            break;
                        }
                        object_motion = &game->node[object_index - 1]->body;
                        object_motion->impulse_x += bounce_x;
                        object_motion->impulse_y += x_or_distance;
                        collision_value = 0x0003FFFF;
                        other_speed_y = game->rec[partner_index]->velocity_x.v;
                        pair_value = game->rec[partner_index]->velocity_y.v;
                        other_speed_y = abs(other_speed_y);
                        pair_value = abs(pair_value);
                        collision_value = collision_value < (other_speed_y + pair_value);
                        if (!collision_value) {
                            x_step = rcos(*game->angle[partner_index],
                                x_or_distance, y_step, other_y);
                            game->rec[partner_index]->velocity_x.v = (x_step << 6);
                            other_x = rsin(*game->angle[partner_index]);
                            game->rec[partner_index]->velocity_y.v = (other_x << 6);
                        }
                        partner_velocity = game->rec[partner_index];
                        object_xy = game->rec[object_index];
                        x_or_distance = partner_velocity->x.w.i;
                        x_step = partner_velocity->velocity_y.w.i;
                        other_x = object_xy->x.w.i;
                        pair_value = partner_velocity->y.w.i;
                        y_step = partner_velocity->velocity_x.w.i;
                        other_y = object_xy->y.w.i;
                        phase_value = x_or_distance + x_step;
                        phase_value -= other_x;
                        collision_value = phase_value;
                        collision_value = abs(collision_value);
                        other_forward_y_gap = (pair_value - y_step) - other_y;
                        other_forward_y_gap = abs(other_forward_y_gap);
                        bounce_x = collision_value + other_forward_y_gap;
                        x_or_distance -= x_step;
                        x_or_distance -= other_x;
                        x_or_distance = abs(x_or_distance);
                        pair_value += y_step;
                        pair_value -= other_y;
                        pair_value = abs(pair_value);
                        x_or_distance += pair_value;
                        if (x_or_distance < bounce_x) {
                            x_or_distance = -partner_velocity->velocity_x.v;
                            bounce_x = partner_velocity->velocity_y.v;
                        } else {
                            x_or_distance = partner_velocity->velocity_x.v;
                            bounce_x = -partner_velocity->velocity_y.v;
                        }
                        if (partner_index == 0) {
                            base_object->impulse_x += bounce_x;
                            base_object->impulse_y += x_or_distance;
                            break;
                        }
                        object_motion = &game->node[partner_index - 1]->body;
                        object_motion->impulse_x += bounce_x;
                        object_motion->impulse_y += x_or_distance;
                    }
                }
            }
        }
        if (resolve_actor_zone_collisions(game->rec[0], &game->runner_zone[0], &base_object->impulse_x, &base_object->impulse_y) != 0) {
            base_object->speed = 0;
        }
        for (object_index = 1; object_index < 4; object_index++) {
            moving_object = &game->node[object_index - 1]->header;
            object_motion = NODE_BODY(moving_object);
            if (resolve_actor_zone_collisions(game->rec[object_index], &game->runner_zone[object_index],
                &object_motion->impulse_x, &object_motion->impulse_y) != 0) {
                object_motion->speed = 0;
            }
        }
    }
}
