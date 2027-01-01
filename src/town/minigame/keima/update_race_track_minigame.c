/* Run the race from the starting line through the payout and resolve collisions between runners
 * and with the track. */
#include "script_symbols.h"
#include "town/system.h"
#include "shared/minigame_body.h"
#include "town/player/record.h"
#include "town/minigame/keima.h"
#include "sdk/abs.h"
#include "common.h"
#include "dungeon/level/movement_limits.h"
#include "town/minigame/payout_data.h"
#include "town/minigame/keima_selection_mask_data.h"
#include "shared/entity_objects.h"
#include "shared/object_node.h"
#include "slus.h"
#include "engine/runtime.h"
#include "town/person/effects.h"
#include "town/minigame.h"
#include "town/shop/object.h"
#include "engine/menu.h"
#include "sdk/gpu_codes.h"
#include "town/shop/display_objects.h"
#include "shared/game_state.h"

#include "sdk/libgte.h"
#include "sdk/rand.h"

enum {
    KEIMA_LANES = 4,
    KEIMA_PATH_ACTORS = KEIMA_LANES - 1,
    KEIMA_PATH_SWAPS = 11,
    KEIMA_GALLOP_STEP = -16,
    KEIMA_CONTACT_HEIGHT = 64,
    KEIMA_CONTACT_DISTANCE = 56,
    KEIMA_MIN_CONTACT_SPEED = WORLD_UNITS(4)
};

/* Countdown lengths in stage order. The initial wait is set by the interface. */
enum {
    KEIMA_SET_OFF_TICKS = 32,
    KEIMA_VIEW_TICKS_LEFT = KEIMA_SET_OFF_TICKS / 2, /* a mark within set-off */
    KEIMA_GALLOP_TICKS = 16,
    KEIMA_TURN_TICKS = 64,
    KEIMA_GROW_TICKS = 16,
    KEIMA_SETTLE_TICKS = 33,
    KEIMA_STAND_TICKS = 16,
    KEIMA_STAY_TICKS = 143,
    KEIMA_LEAVE_TICKS = 30
};

enum {
    KEIMA_BASE_SPIN = 300,
    KEIMA_SETTLE_SCALE = 7900,
    KEIMA_CENTRE_SPRITE = 4
};

static __inline__ s32 tick_race_countdown(KeimaState *game) {
    game->timer--;
    return (s16)game->timer <= 0;
}

static __inline__ void next_race_stage(KeimaState *game, s32 ticks) {
    game->timer = ticks;
    game->stage++;
}

static __inline__ void maybe_kick_up_dust(KeimaState *game, s32 lane, s32 roll) {
    if (roll % 3 == 0) {
        spawn_person_radial_effects(game->runner_positions[lane]);
    }
}

static __inline__ void open_race_result_panel(KeimaState *game) {
    KeimaFadeState panel;

    panel.x = 40;
    panel.y = 88;
    panel.width = 240;
    panel.height = 80;
    panel.tpage_mode = BLEND_RATE_SUBTRACT;
    panel.flags = MENU_LINE_SEMI_TRANS;
    panel.color = 0;
    panel.phase = KEIMA_TIMED_BRIGHTEN;
    panel.delay = 8;
    panel.owner = game;
    create_menu_line_object_b(&update_timed_color_fade, &panel);
}

/* Returns the stored timer in the high half: zero or less once it has run out. */
static __inline__ s32 store_result_timer_and_scale(KeimaState *game, u32 ticks, s32 new_scale) {
    game->timer = ticks;
    ticks <<= 16;
    game->result_scale = new_scale;
    return ticks;
}

static __inline__ s32 take_race_instalment(s32 amount) {
    keima_payout_remaining -= amount;
    return amount;
}

/* The two centre sprites share a source and position. A negative X reverses the spin. */
static __inline__ void show_race_result(KeimaState *game, s32 scale_enabled) {
    func_80023E6C(80, game->finishers[0], game, scale_enabled);
    func_80023E6C(-240, game->finishers[1], game, scale_enabled);
    func_80023E6C(160, KEIMA_CENTRE_SPRITE, game, scale_enabled);
    func_80023E6C(-160, KEIMA_CENTRE_SPRITE, game, scale_enabled);
}

/* One unit of rcos or rsin as a velocity: a full facing gives the minimum contact speed. */
static __inline__ s32 race_contact_component(s32 direction) {
    return direction * (KEIMA_MIN_CONTACT_SPEED / ONE);
}

static __inline__ s32 race_contact_speed(const ObjectPosition *position) {
    return abs(position->velocity_x.v) + abs(position->velocity_y.v);
}

/* Which way a racer is pushed on contact: sideways to its own velocity, to the side that leaves the greater
 * Manhattan distance to the other racer after one step. Until the test, the two impulses hold these distances.
 * The test chooses the greater separation; the second step wins a tie. */
#define CHOOSE_RACE_IMPULSE(racer, opponent, impulse_x, impulse_y) {                                \
    const ObjectPosition *moving = (racer);                                                         \
    const ObjectPosition *other = (opponent); \
                                                                                                      \
    /* After a step of (+vy, -vx), then after one of (-vy, +vx). */                                 \
    impulse_x = abs(moving->x.w.i + moving->velocity_y.w.i - other->x.w.i) +                        \
                abs(moving->y.w.i - moving->velocity_x.w.i - other->y.w.i);                         \
    impulse_y = abs(moving->x.w.i - moving->velocity_y.w.i - other->x.w.i) +                        \
                abs(moving->y.w.i + moving->velocity_x.w.i - other->y.w.i);                         \
    if (impulse_y < impulse_x) {                                                                    \
        impulse_y = -moving->velocity_x.v;                                                          \
        impulse_x = moving->velocity_y.v;                                                           \
    } else {                                                                                        \
        impulse_y = moving->velocity_x.v;                                                           \
        impulse_x = -moving->velocity_y.v;                                                          \
    }                                                                                               \
}

static __inline__ void deflect_race_player(TownPlayerRecord *player, s32 impulse_x, s32 impulse_y) {
    player->impulse_x += impulse_x;
    player->impulse_y += impulse_y;
}

static __inline__ void deflect_path_runner(KeimaPathActor *runner, s32 impulse_x, s32 impulse_y) {
    runner->impulse_x += impulse_x;
    runner->impulse_y += impulse_y;
}

static __inline__ s32 resolve_race_zone(KeimaState *game, s32 lane, s32 *impulse_x, s32 *impulse_y) {
    return resolve_actor_zone_collisions(game->runner_positions[lane], &game->runner_zone[lane], impulse_x, impulse_y);
}

/* SD_Call: the sounds of the Keima race. */
enum KeimaSound {
    AUDIO_KEIMA_SET_OFF = 0x521, /* Play the starting cue when the lineup countdown ends and the player sets off */
    AUDIO_KEIMA_SET_OFF_MIDPOINT = 0x700, /* Play the cue halfway through set-off as the other runners change view */
    /* Play at the set-off midpoint and again with 100 ticks left on the results display */
    AUDIO_KEIMA_START_AND_RESULTS = 0x702,
    /* Stop the matching 0x702 voices as the opening gallop ends and the player takes control */
    AUDIO_KEIMA_STOP_START_AND_RESULTS = 0x1702,
};

/* Run one race tick. The movement callbacks count laps and record finishers.
 * Payout, sprites and contacts use the stage reached by the end of the switch. */
void update_race_track_minigame(KeimaState *game) {
    s16 stage;
    /* BYTES: This and scale_or_step carry several values in turn. Separate locals compile to other code. */
    s32 timer_angle_or_step;
    s32 time_left;
    s32 scale_or_step;
    s32 index;
    s32 partner_index;
    /* BYTES: A runner in the shuffle, then a distance and the X impulse. Separate locals compile to other code. */
    s32 swap_or_impulse;
    KeimaPathActor *runner;
    TownPlayerRecord *player;

    stage = game->stage;
    player = &town_player_record;

    switch (stage) {
    case KEIMA_RACE_LINE_UP:
        /* Clear the four lap times, preserving the best lap in slot 4. */
        for (index = KEIMA_LAPS - 1; index >= 0; index--) {
            game->times[index] = 0;
        }

        /* The player has lane zero. Node i owns lane i + 1. */
        game->finishers[0] = game->finishers[1] = -1;
        game->runner_positions[KEIMA_PLAYER_LANE] = &view_reference_entity;
        game->angle[KEIMA_PLAYER_LANE] = &player->facing;
        for (index = KEIMA_PATH_ACTORS - 1; index >= 0; index--) {
            game->runner_positions[index + KEIMA_FIRST_PATH_LANE] = game->node[index]->header.position;
            runner = &game->node[index]->body;
            runner->state = KEIMA_RUNNER_SET_FRAMES;
            runner->speed = 0;
            runner->progress.checkpoint_index = 0;
            runner->progress.lap_count = 0;
            game->angle[index + KEIMA_FIRST_PATH_LANE] = &runner->facing;
        }

        /* Space the racers one tile apart on the starting line. */
        player->ride_decision_or_race_phase = KEIMA_PLAYER_STANDS;
        for (index = KEIMA_LANES - 1; index >= 0; index--) {
            ObjectPosition *init_position;

            game->runner_positions[index]->x.v = WORLD_UNITS(4096);
            game->runner_positions[index]->y.v = WORLD_UNITS(TILE_SIZE) * index + WORLD_UNITS(992);
            init_position = game->runner_positions[index];
            init_position->velocity_x.v = init_position->velocity_y.v = init_position->velocity_z.v = 0;
            init_position->z.v = 0;
            game->runner_zone[index] = 0;
        }
        game->stage++;
        /* fall through to the first countdown tick */
    case KEIMA_RACE_WAIT:
        if (tick_race_countdown(game)) {
            player->ride_decision_or_race_phase = KEIMA_PLAYER_SETS_OFF;
            next_race_stage(game, KEIMA_SET_OFF_TICKS);
            SD_Call(AUDIO_KEIMA_SET_OFF);
        }
        break;

    case KEIMA_RACE_SET_OFF:
        /* Change the runners' frames for the new view halfway through set-off. */
        if ((s16)game->timer == KEIMA_VIEW_TICKS_LEFT) {
            SD_Call(AUDIO_KEIMA_SET_OFF_MIDPOINT);
            SD_Call(AUDIO_KEIMA_START_AND_RESULTS);
            for (index = KEIMA_PATH_ACTORS - 1; index >= 0; index--) {
                game->node[index]->body.state = KEIMA_RUNNER_SET_VIEW;
            }
        }

        /* Accelerate from one to fifteen units per tick along negative X. */
        if ((s16)game->timer < KEIMA_VIEW_TICKS_LEFT) {
            for (index = KEIMA_LANES - 1; index >= 0; index--) {
                game->runner_positions[index]->x.v += WORLD_UNITS(KEIMA_GALLOP_STEP) +
                                                      WORLD_UNITS((s16)game->timer);
                maybe_kick_up_dust(game, index, rand());
            }
        }
        if (tick_race_countdown(game)) {
            player->ride_decision_or_race_phase = KEIMA_PLAYER_GALLOPS;
            next_race_stage(game, KEIMA_GALLOP_TICKS);
        }
        break;

    case KEIMA_RACE_GALLOP:
        /* Hold the whole field at the same pace while the camera keeps turning. */
        for (index = KEIMA_LANES - 1; index >= 0; index--) {
            game->runner_positions[index]->x.v += WORLD_UNITS(KEIMA_GALLOP_STEP);
            maybe_kick_up_dust(game, index, rand());
        }
        if (tick_race_countdown(game)) {
            /* BYTES: The state of the three opponents, then a path in the shuffle. Separate locals compile to other code. */
            s32 path_or_state;

            /* Give the player control and start each opponent at its first waypoint. */
            player->ride_decision_or_race_phase = KEIMA_PLAYER_RACES;
            index = KEIMA_PATH_ACTORS - 1;
            path_or_state = KEIMA_RUNNER_RUN;
            while (index >= 0) {
                runner = &game->node[index]->body;
                runner->path_index = index;
                runner->state = path_or_state;
                runner->waypoint_index = 0;
                runner->speed = WORLD_UNITS(12);
                index--;
            }

            /* Shuffle paths in place. A pair of equal draws still counts as a swap. */
            for (index = KEIMA_PATH_SWAPS - 1; index >= 0; index--) {
                partner_index = rand() % KEIMA_PATH_ACTORS;
                swap_or_impulse = rand() % KEIMA_PATH_ACTORS;
                path_or_state = game->node[partner_index]->body.path_index;
                game->node[partner_index]->body.path_index =
                    game->node[swap_or_impulse]->body.path_index;
                game->node[swap_or_impulse]->body.path_index = path_or_state;
            }
            SD_Call(AUDIO_KEIMA_STOP_START_AND_RESULTS);
            game->stage++;
        }
        break;

    case KEIMA_RACE_RACE:
        /* Wait for two different racers to complete four laps. */
        game->timer++;
        if (game->finishers[1] >= 0) {
            /* Record a player win before sorting the two lanes for display. */
            if (game->finishers[0] != KEIMA_PLAYER_LANE) {
                clear_resident_bit(F_sbs10_pad23);
            } else {
                set_resident_bit(F_sbs10_pad23);
            }
            index = game->finishers[0];
            if (game->finishers[1] < index) {
                game->finishers[0] = game->finishers[1];
                game->finishers[1] = index;
            }

            /* A ticket wins in either order. Each finishing lane contributes one bit. */
            index = (1 << game->finishers[0]) + (1 << game->finishers[1]);
            if (keima_selection_mask != index) {
                keima_payout_remaining = 0;
            }

            /* Start the sprites at quarter size. The panel fades on its own timer. */
            game->timer = KEIMA_TURN_TICKS;
            game->result_scale = ONE / 4;
            game->result_angle_z = 0;
            open_race_result_panel(game);
            game->stage++;
        }
        break;

    case KEIMA_RACE_RESULT_TURNS:
        /* Add twice the remaining tick count to the base spin. */
        timer_angle_or_step = game->result_angle_z;
        scale_or_step = game->timer;
        timer_angle_or_step += KEIMA_BASE_SPIN;
        scale_or_step <<= 1;
        timer_angle_or_step += scale_or_step;
        scale_or_step = game->result_scale;
        game->result_angle_z = timer_angle_or_step;

        timer_angle_or_step = game->timer;
        scale_or_step += 16;
        timer_angle_or_step--;
        timer_angle_or_step = store_result_timer_and_scale(game, timer_angle_or_step, scale_or_step);
        if (timer_angle_or_step <= 0) {
            if (keima_selection_mask != KEIMA_NO_SELECTION) {
                /* Display town money even if the ticket lost. */
                race_track_payout_widget = create_floating_number_widget(NULL, -80, 64);
            }
            next_race_stage(game, KEIMA_GROW_TICKS);
        }
        break;

    case KEIMA_RACE_RESULT_GROWS:
        /* Reduce the spin by eight for each elapsed tick. */
        scale_or_step = KEIMA_GROW_TICKS;
        timer_angle_or_step = game->result_angle_z;
        time_left = game->timer;
        timer_angle_or_step += KEIMA_BASE_SPIN;
        scale_or_step -= time_left;
        scale_or_step <<= 3;
        timer_angle_or_step -= scale_or_step;
        game->result_angle_z = timer_angle_or_step;

        timer_angle_or_step = game->timer;
        scale_or_step = game->result_scale;
        timer_angle_or_step--;
        timer_angle_or_step = store_result_timer_and_scale(game, timer_angle_or_step, scale_or_step + 350);
        if (timer_angle_or_step <= 0) {
            next_race_stage(game, KEIMA_SETTLE_TICKS);
        }
        break;

    case KEIMA_RACE_RESULT_SETTLES:
        /* Ease the scale halfway to its target each tick, then stop the spin. */
        game->result_angle_z += 160;
        game->result_scale += (KEIMA_SETTLE_SCALE - (s16)game->result_scale) >> 1;
        if (tick_race_countdown(game)) {
            game->result_angle_z = 0;
            next_race_stage(game, KEIMA_STAND_TICKS);
        }
        break;

    case KEIMA_RACE_RESULT_STANDS:
        /* The half step rounds down, so aim one unit above twice normal size. */
        timer_angle_or_step = 2 * ONE + 1;
        scale_or_step = (s16)game->result_scale;
        time_left = game->timer;
        timer_angle_or_step -= scale_or_step;
        timer_angle_or_step >>= 1;
        scale_or_step = game->result_scale;
        time_left--;
        time_left = store_result_timer_and_scale(game, time_left, scale_or_step + timer_angle_or_step);
        if (time_left <= 0) {
            if (keima_selection_mask != KEIMA_NO_SELECTION) {
                /* Pay the balance and begin closing the money display. */
                GAME_STATE->town_money += keima_payout_remaining;
                set_advance_inner_value_callback(race_track_payout_widget);
            }
            next_race_stage(game, KEIMA_STAY_TICKS);
        }
        break;

    case KEIMA_RACE_RESULT_STAYS:
        if ((s16)game->timer == 100) {
            SD_Call(AUDIO_KEIMA_START_AND_RESULTS);
        }
        if (tick_race_countdown(game)) {
            SD_Call(AUDIO_STOP_EFFECTS);
            game->timer = KEIMA_LEAVE_TICKS;

            /* Tell the time labels and background panel to close. */
            game->flags |= KEIMA_CLOSE_DISPLAYS;
            game->stage++;
        }
        break;

    case KEIMA_RACE_LEAVE:
        /* The player callback changes maps after the closing delay. */
        if (tick_race_countdown(game)) {
            player->ride_decision_or_race_phase = KEIMA_PLAYER_LEAVES;
            game->stage++;
        }
        break;
    }

    /* Pay at most one instalment per tick from GROWS through STANDS. */
    if (game->stage >= KEIMA_RACE_RESULT_GROWS && game->stage <= KEIMA_RACE_RESULT_STANDS) {
        if (keima_payout_remaining >= 1000) {
            GAME_STATE->town_money += take_race_instalment(1000);
        } else if (keima_payout_remaining >= 100) {
            GAME_STATE->town_money += take_race_instalment(100);
        }
    }

    /* Keep drawing the finishers and centre pair while the result is on display. */
    if (game->stage >= KEIMA_RACE_RESULT_TURNS && game->stage <= KEIMA_RACE_RESULT_STAYS) {
        /* Turn off the scale flag for sprites created during the hold. */
        index = (s16)game->stage < KEIMA_RACE_RESULT_STAYS;
        show_race_result(game, index);
    }

    /* Start checking contacts when the player gains control. Continue during results. */
    if ((s16)game->stage < KEIMA_RACE_RACE) {
        return;
    }

    for (index = 0; index < KEIMA_LANES - 1; index++) {
        for (partner_index = index + 1; partner_index < KEIMA_LANES; partner_index++) {
            s32 impulse_y;

            /* Racers at least 64 units apart vertically pass over one another. */
            if (abs(game->runner_positions[index]->z.w.i - game->runner_positions[partner_index]->z.w.i) >=
                    KEIMA_CONTACT_HEIGHT ||
                abs(game->runner_positions[index]->x.w.i - game->runner_positions[partner_index]->x.w.i) +
                        abs(game->runner_positions[index]->y.w.i - game->runner_positions[partner_index]->y.w.i) >=
                    KEIMA_CONTACT_DISTANCE) {
                continue;
            }

            /* Below four units of |vx| + |vy|, use four units in the runners' (cos, sin) convention.
             * BUG: Koh moves by (sin, cos), so the push can send him forward or backward instead of sideways. */
            if (race_contact_speed(game->runner_positions[index]) < KEIMA_MIN_CONTACT_SPEED) {
                game->runner_positions[index]->velocity_x.v = race_contact_component(rcos(*game->angle[index]));
                game->runner_positions[index]->velocity_y.v = race_contact_component(rsin(*game->angle[index]));
            }

            CHOOSE_RACE_IMPULSE(game->runner_positions[index], game->runner_positions[partner_index], swap_or_impulse,
                                impulse_y);
            if (index == KEIMA_PLAYER_LANE) {
                /* Only the player takes this hit. Skip the rest of lane zero's pairs. */
                deflect_race_player(player, swap_or_impulse, impulse_y);
                break;
            }
            runner = &game->node[index - KEIMA_FIRST_PATH_LANE]->body;
            deflect_path_runner(runner, swap_or_impulse, impulse_y);

            /* Two path actors each get an impulse based on their own velocity. */
            if (race_contact_speed(game->runner_positions[partner_index]) < KEIMA_MIN_CONTACT_SPEED) {
                game->runner_positions[partner_index]->velocity_x.v =
                    race_contact_component(rcos(*game->angle[partner_index]));
                game->runner_positions[partner_index]->velocity_y.v =
                    race_contact_component(rsin(*game->angle[partner_index]));
            }

            CHOOSE_RACE_IMPULSE(game->runner_positions[partner_index], game->runner_positions[index], swap_or_impulse,
                                impulse_y);
            /* BYTES: Removing this unreachable lane-zero test changes the branch layout. */
            if (partner_index == KEIMA_PLAYER_LANE) {
                deflect_race_player(player, swap_or_impulse, impulse_y);
                break;
            }
            runner = &game->node[partner_index - KEIMA_FIRST_PATH_LANE]->body;
            deflect_path_runner(runner, swap_or_impulse, impulse_y);
        }
    }

    /* Check every lane against track boundaries and linked boxes. */
    if (resolve_race_zone(game, KEIMA_PLAYER_LANE, &player->impulse_x, &player->impulse_y) != 0) {
        player->speed = 0;
    }
    for (index = KEIMA_FIRST_PATH_LANE; index < KEIMA_LANES; index++) {
        runner = &game->node[index - KEIMA_FIRST_PATH_LANE]->body;
        if (resolve_race_zone(game, index, &runner->impulse_x, &runner->impulse_y) != 0) {
            runner->speed = 0;
        }
    }
}
