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

#include "town/shop/display_objects.h"
#include "shared/game_state.h"
#include "script_symbols.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

/* Run the race by stage: line up and drive the runners, check the first two against the bet and add any payout to
 * the town money.
 * BUG: below four units an update the push at a touch uses a made-up velocity along the facing, with cosine for x
 * and sine for y. The player's facing means the other way round, so a slow Koh jerks forward and back instead of
 * moving aside. */
void update_race_track_minigame(KeimaState *game) {
    KeimaFadeState dialog_args;
    s32 x_or_distance;
    s16 state;
    s32 transition_timer;
    s32 scroll;
    s32 phase_value;
    s32 initial_speed;
    s32 shuffle_value;
    ObjectNodeHeader *moving_object;
    s32 object_index;
    s32 partner_index;
    s32 bounce_x;
    u16 effect_state;
    KeimaPathActor *object_motion;
    ObjectPosition *object_velocity;
    ObjectPosition *partner_velocity;
    ObjectPosition *partner_xy;
    ObjectPosition *object_xy;
    TownPlayerRecord *base_object;
    ObjectPosition *init_position;

    state = game->stage;
    base_object = &town_player_record;
    switch (state) {
    case KEIMA_RACE_LINE_UP:
        for (object_index = 3; object_index >= 0; object_index--) {
            game->times[object_index] = 0;
        }
        object_index = 2;
        game->finishers[0] = game->finishers[1] = -1;
        game->runner_positions[0] = &view_reference_entity;
        game->angle[0] = &base_object->facing;
        for (; object_index >= 0; object_index--) {
            game->runner_positions[object_index + 1] = game->node[object_index]->header.position;
            object_motion = &game->node[object_index]->body;
            object_motion->state = KEIMA_RUNNER_SET_FRAMES;
            object_motion->speed = 0;
            object_motion->progress.checkpoint_index = 0;
            object_motion->progress.lap_count = 0;
            game->angle[object_index + 1] = &object_motion->facing;
        }
        base_object->state = KEIMA_PLAYER_STANDS;
        for (object_index = 3; object_index >= 0; object_index--) {
            game->runner_positions[object_index]->x.v = WORLD_UNITS(0x1000);
            game->runner_positions[object_index]->y.v = (object_index << 22) + 0x03E00000;
            init_position = game->runner_positions[object_index];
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
            for (object_index = 2; object_index >= 0; object_index--) {
                game->node[object_index]->body.state = KEIMA_RUNNER_SET_VIEW;
            }
        }
        if ((s16) game->timer < 0x10) {
            for (object_index = 3; object_index >= 0; object_index--) {
                game->runner_positions[object_index]->x.v += ((s16)game->timer << 16) - 0x100000;
                if (rand() % 3 == 0) {
                    spawn_person_radial_effects(game->runner_positions[object_index]);
                }
            }
        }
        game->timer--;
        if ((s16)game->timer <= 0) {
            base_object->state = KEIMA_PLAYER_GALLOPS;
            game->timer = 0x10;
            game->stage++;
        }
        break;
    case KEIMA_RACE_GALLOP:
        for (object_index = 3; object_index >= 0; object_index--) {
            game->runner_positions[object_index]->x.v += WORLD_UNITS(-16);
            if (rand() % 3 == 0) {
                spawn_person_radial_effects(game->runner_positions[object_index]);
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
            object_index = (1 << game->finishers[0]) + (1 << game->finishers[1]);
            if (keima_selection_mask != object_index) {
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
            dialog_args.flags = 1;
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
            if (keima_selection_mask != 0) {
                race_track_payout_widget = create_floating_number_widget(0, -0x50, 0x40);
            }
            game->timer = 0x10;
            game->stage++;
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
            game->timer = 0x21;
            game->stage++;
        }
        break;
    case KEIMA_RACE_RESULT_SETTLES:
        game->result_angle_z += 0xA0;
        game->result_scale += (0x1EDC - (s16)game->result_scale) >> 1;
        game->timer--;
        if ((s16)game->timer <= 0) {
            game->result_angle_z = 0;
            game->timer = 0x10;
            game->stage++;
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
                if (abs(game->runner_positions[object_index]->z.w.i - game->runner_positions[partner_index]->z.w.i) < 0x40 &&
                    abs(game->runner_positions[object_index]->x.w.i - game->runner_positions[partner_index]->x.w.i) +
                        abs(game->runner_positions[object_index]->y.w.i - game->runner_positions[partner_index]->y.w.i) < 0x38) {
                    if (abs(game->runner_positions[object_index]->velocity_x.v) + abs(game->runner_positions[object_index]->velocity_y.v) < 0x40000) {
                        game->runner_positions[object_index]->velocity_x.v = rcos(*game->angle[object_index]) << 6;
                        game->runner_positions[object_index]->velocity_y.v = rsin(*game->angle[object_index]) << 6;
                    }
                    object_velocity = game->runner_positions[object_index];
                    partner_xy = game->runner_positions[partner_index];
                    bounce_x = abs(object_velocity->x.w.i + object_velocity->velocity_y.w.i - partner_xy->x.w.i) + abs(object_velocity->y.w.i - object_velocity->velocity_x.w.i - partner_xy->y.w.i);
                    x_or_distance = abs(object_velocity->x.w.i - object_velocity->velocity_y.w.i - partner_xy->x.w.i) + abs(object_velocity->y.w.i + object_velocity->velocity_x.w.i - partner_xy->y.w.i);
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
                    if (abs(game->runner_positions[partner_index]->velocity_x.v) + abs(game->runner_positions[partner_index]->velocity_y.v) < 0x40000) {
                        game->runner_positions[partner_index]->velocity_x.v = rcos(*game->angle[partner_index]) << 6;
                        game->runner_positions[partner_index]->velocity_y.v = rsin(*game->angle[partner_index]) << 6;
                    }
                    partner_velocity = game->runner_positions[partner_index];
                    object_xy = game->runner_positions[object_index];
                    bounce_x = abs(partner_velocity->x.w.i + partner_velocity->velocity_y.w.i - object_xy->x.w.i) + abs(partner_velocity->y.w.i - partner_velocity->velocity_x.w.i - object_xy->y.w.i);
                    x_or_distance = abs(partner_velocity->x.w.i - partner_velocity->velocity_y.w.i - object_xy->x.w.i) + abs(partner_velocity->y.w.i + partner_velocity->velocity_x.w.i - object_xy->y.w.i);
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
        if (resolve_actor_zone_collisions(game->runner_positions[0], &game->runner_zone[0], &base_object->impulse_x, &base_object->impulse_y) != 0) {
            base_object->speed = 0;
        }
        for (object_index = 1; object_index < 4; object_index++) {
            moving_object = &game->node[object_index - 1]->header;
            object_motion = NODE_BODY(moving_object);
            if (resolve_actor_zone_collisions(game->runner_positions[object_index], &game->runner_zone[object_index],
                &object_motion->impulse_x, &object_motion->impulse_y) != 0) {
                object_motion->speed = 0;
            }
        }
    }
}
