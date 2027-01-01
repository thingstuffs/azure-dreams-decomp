#include "town/scene/collection.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/animation/score_motion_data.h"
#include "town/scene/value_total_data.h"
#include "shared/pad_state.h"

#define SLOTS_CREDIT OLD_SLOTS_UNIT
#include "town/minigame/slot_machine_play.h"

/* Turn the newly allocated node into a collectible coin. */
static __inline__ void init_slot_coin(ObjectNodeHeader *coin, SlotMachineBody *machine,
                                      ObjectPosition *position, s16 *coin_counts,
                                      const u8 *interaction_script) {
    SlotPayoutBody *payout_body;
    SpriteFrameState *coin_sprite;

    coin->update_callback = old_slots_update_payout_object;
    launch_slot_coin(coin, position);
    payout_body = NODE_BODY(coin);
    old_minigame_register_node(coin, old_minigame_project_sprite_chain);

    coin_sprite = coin->sprite;
    coin_sprite->scale_x = coin_sprite->scale_y = ONE;

    /* Drop the largest remaining denomination first. */
    if (coin_counts[SLOTS_HUNDREDS] != 0) {
        coin_counts[SLOTS_HUNDREDS]--;
        payout_body->place = SLOTS_HUNDREDS;
    } else if (coin_counts[SLOTS_TENS] != 0) {
        coin_counts[SLOTS_TENS]--;
        payout_body->place = SLOTS_TENS;
        coin_sprite->clut -= SLOTS_COIN_CLUT_STEP;
    } else if (coin_counts[SLOTS_ONES] != 0) {
        coin_counts[SLOTS_ONES]--;
        payout_body->place = SLOTS_ONES;
        coin_sprite->clut += SLOTS_COIN_CLUT_STEP;
    }

    coin_sprite->frame_entry = old_coin_animation_frames;
    coin_sprite->source = score_sprite_initial_value[0];
    coin_sprite->frame_index = 0;
    coin_sprite->frame_ticks = 0;
    coin_sprite->color.word = COLOR_NEUTRAL;

    payout_body->machine = machine;
    payout_body->interaction_script = interaction_script;
    func_8023FA58(&payout_body->scene, coin->position, &falling_object_bounds);
}

/* Take a bet, score the stopped reels and release the winnings as pickups.
 * Circle starts the spin and stops one reel per press. Cross cancels the bet. */
void old_slots_update_machine(SlotMachineBody *machine, ObjectPosition *position) {
    DevkitGameWork *input = &devkit_game_work;
    const u8 *interaction_script = devkit_slot_machine_empty_interaction_script;
    /* BYTES: A bare grid cuts the stack offsets of the same cells by 88 bytes. */
    struct MatrixFrame {
        s32 pad[22];
        s32 values[SLOTS_REELS][SLOTS_ROWS];
    } matrix_frame;

    /* BYTES: Splitting these locals by phase puts the same values in different registers. */
    s32 index_or_payout;
    s32 row_or_digit_sum;
    ObjectNodeHeader *jackpot_or_coin;
    u16 *bet;
    s16 *ticks;
    s16 *state;
    s16 *digits;

    switch (machine->state) {
    case SLOTS_RESET:
        machine->win_flags = 0;
        machine->bet = SLOTS_NO_BET;
        old_minigame_return_town_player_to_standing();
        machine->state = SLOTS_WAIT_FOR_PLAYER;
    /* fallthrough */
    case SLOTS_WAIT_FOR_PLAYER:
        /* Reserve the first credit on contact with the machine trigger. */
        if (scene_value_total < SLOTS_CREDIT) {
            return;
        }
        if (old_minigame_test_three_axis_box_overlap(&devkit_slot_machine_trigger_bounds, position) == 0) {
            return;
        }
        slot_machine_bet_effect[0] = old_minigame_create_floating_number_widget(NULL, -80, 64);
        devkit_player_record.facing = 0;
        old_minigame_stop_scene_player_and_defer_action_setup();
        scene_value_total -= SLOTS_CREDIT;
        /* BYTES: Direct stores set the same fields but move the initial debit. */
        bet = &machine->bet;
        ticks = &machine->ticks_or_reel_index;
        state = &machine->state;

        *bet = SLOTS_MIN_BET;
        *ticks = SLOTS_REPEAT_DELAY;
        *state = SLOTS_BET;
        return;

    case SLOTS_BET:
        /* Up and Down share one repeat delay. Releasing both restarts it. */
        update_slot_bet_repeat(machine, input->buttons);
        if (((input->pressed_buttons & PAD_UP) ||
             ((input->buttons & PAD_UP) && machine->ticks_or_reel_index <= 0)) &&
            machine->bet < SLOTS_MAX_BET) {
            u32 *balance;

            if (scene_value_total < SLOTS_CREDIT) {
                return;
            }
            bet = &machine->bet;
            ++*bet;
            /* BYTES: Read straight from the total, the code differs. */
            balance = &scene_value_total;
            scene_value_total = *balance - SLOTS_CREDIT;
            return;
        }

        if (((input->pressed_buttons & PAD_DOWN) ||
             ((input->buttons & PAD_DOWN) && machine->ticks_or_reel_index <= 0)) &&
            machine->bet > SLOTS_MIN_BET) {
            scene_value_total += SLOTS_CREDIT;
            bet = &machine->bet;
            (*bet)--;
            return;
        }

        if ((input->pressed_buttons & PAD_CROSS) != 0) {
            begin_slot_close(machine);
            return;
        }

        if ((input->pressed_buttons & PAD_CIRCLE) == 0 || machine->bet == SLOTS_NO_BET) {
            return;
        }
        machine->ticks_or_reel_index = SLOTS_LEVER_DELAY;
        machine->state = SLOTS_PULL_LEVER;
        return;

    case SLOTS_CLOSE:
        /* Only a canceled bet still has a stake to refund. */
        if (--machine->ticks_or_reel_index > 0) {
            return;
        }
        scene_value_total += machine->bet * SLOTS_CREDIT;
        old_minigame_set_advance_inner_value_callback(slot_machine_bet_effect[0]);
        machine->state = SLOTS_RESET;
        return;

    case SLOTS_PULL_LEVER:
        if (--machine->ticks_or_reel_index > 0) {
            return;
        }
        for (index_or_payout = SLOTS_REELS - 1; index_or_payout >= 0; index_or_payout--) {
            machine->reels[index_or_payout]->body.state = SLOT_REEL_SPEEDS_UP;
        }
        machine->state = SLOTS_SPIN_UP;
        return;

    case SLOTS_SPIN_UP:
        /* The lever countdown left ticks_or_reel_index at zero, the index of the first reel. */
        if (machine->reels[machine->ticks_or_reel_index]->body.state != SLOT_REEL_SPINS) {
            return;
        }
        machine->state = SLOTS_SPIN;
        machine->stop_delay = 0;
        return;

    case SLOTS_SPIN:
        /* Accept at most one stop per press, with a pause between reels. */
        if (machine->stop_delay-- <= 0) {
            machine->stop_delay = 0;
        }
        if ((input->pressed_buttons & PAD_CIRCLE) != 0 &&
            machine->stop_delay == 0) {
            stop_next_slot_reel(machine);
        }

        /* The last stop fixes the symbols while the strips finish scrolling into place. */
        if (machine->ticks_or_reel_index != SLOTS_REELS) {
            return;
        }
        machine->payout = 0;

        /* Read the three rows that count from each circular strip. */
        for (index_or_payout = SLOTS_REELS - 1; index_or_payout >= 0; index_or_payout--) {
            for (row_or_digit_sum = SLOTS_ROWS - 1; row_or_digit_sum >= 0; row_or_digit_sum--) {
                matrix_frame.values[index_or_payout][row_or_digit_sum] =
                    slot_machine_symbol_strips[index_or_payout][(row_or_digit_sum +
                                                                 machine->reels[index_or_payout]->body.strip_position) %
                                                                SLOTS_STRIP_LENGTH];
            }
        }

        /* Each credit adds a group of lines. All wins pay at the full bet. */
        for (index_or_payout = 0; index_or_payout < machine->bet; index_or_payout++) {
            const s16 *payouts = slot_machine_payout_multipliers;

            switch (index_or_payout) {
            case SLOTS_CENTER_ROW:
                score_slot_row(machine, payouts, matrix_frame.values, SLOTS_LINE_MIDDLE, SLOT_MIDDLE_ROW);
                break;

            case SLOTS_OUTER_ROWS:
                score_slot_row(machine, payouts, matrix_frame.values, SLOTS_LINE_ROW_0, SLOT_BOTTOM_ROW);
                score_slot_row(machine, payouts, matrix_frame.values, SLOTS_LINE_ROW_2, SLOT_TOP_ROW);
                break;

            case SLOTS_DIAGONALS:
                score_slot_diagonal(machine, payouts, matrix_frame.values,
                                    SLOTS_LINE_DIAGONAL_0, SLOT_BOTTOM_ROW, SLOT_MIDDLE_ROW, SLOT_TOP_ROW);
                score_slot_diagonal(machine, payouts, matrix_frame.values,
                                    SLOTS_LINE_DIAGONAL_2, SLOT_TOP_ROW, SLOT_MIDDLE_ROW, SLOT_BOTTOM_ROW);
                break;
            }
        }

        if (machine->payout == 0) {
            machine->bet = SLOTS_NO_BET;
            begin_slot_close(machine);
            return;
        }

        /* Failure to allocate the jackpot animation leaves the prize intact. */
        if ((machine->win_flags & SLOTS_JACKPOT) != 0) {
            jackpot_or_coin =
                old_minigame_allocate_flagged_object_node(NODE_ANIMATION);
            if (jackpot_or_coin != NULL) {
                jackpot_or_coin->update_callback = old_slots_cycle_jackpot_palettes;
            }
        }

        /* The three low digits count coins worth 1, 10 and 100 credits. */
        digits = slot_machine_payout_digits;
        index_or_payout = machine->payout / SLOTS_CREDIT;

        digits[SLOTS_ONES] = index_or_payout % 10;
        row_or_digit_sum = digits[SLOTS_ONES];
        digits[SLOTS_TENS] = index_or_payout / 10 % 10;
        row_or_digit_sum += digits[SLOTS_TENS];
        digits[SLOTS_HUNDREDS] = index_or_payout / 100 % 10;
        row_or_digit_sum += digits[SLOTS_HUNDREDS];

        change_slot_coins(digits, row_or_digit_sum);
        machine->ticks_or_reel_index = 0;
        machine->state = SLOTS_PAY_OUT;
        return;

    case SLOTS_PAY_OUT: {
        s16 *coin_counts;

        /* Restore the player action on tick nine, independently of the coin interval. */
        machine->ticks_or_reel_index++;
        if (machine->ticks_or_reel_index == SLOTS_RESUME_TICK) {
            old_minigame_return_town_player_to_standing();
        }
        if ((machine->ticks_or_reel_index & (SLOTS_COIN_INTERVAL - 1)) != 0) {
            return;
        }

        /* Close only after an interval in which no pickup set the live bit. */
        coin_counts = slot_machine_payout_digits;
        if (coin_counts[SLOTS_ONES] + coin_counts[SLOTS_TENS] + coin_counts[SLOTS_HUNDREDS] == 0) {
            if ((machine->win_flags & SLOTS_COIN_ALIVE) == 0) {
                ObjectNodeHeader *bet_effect = slot_machine_bet_effect[0];

                machine->bet = SLOTS_NO_BET;
                old_minigame_set_advance_inner_value_callback(bet_effect);
                begin_slot_close(machine);
            }
            /* Every live pickup sets this bit again on its next update. */
            machine->win_flags &= ~SLOTS_COIN_ALIVE;
            return;
        }

        jackpot_or_coin =
            old_minigame_allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        if (jackpot_or_coin == NULL) {
            return;
        }
        init_slot_coin(jackpot_or_coin, machine, position, coin_counts, interaction_script);
        return;
    }
    }
}
