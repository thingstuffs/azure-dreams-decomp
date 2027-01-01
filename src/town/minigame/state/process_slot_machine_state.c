#include "shared/audio_commands.h"
#include "engine/node/registration.h"
#include "shared/object_node.h"
#include "town/minigame.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "town/person/position.h"
#include "town/shop/object.h"
#include "town/minigame/state.h"
#include "town/minigame/pickup_bounds_data.h"
#include "town/menu.h"
#include "town/player.h"
#include "town/data.h"
#include "town/scene.h"
#include "town/shop/display_objects.h"
#include "slus.h"
#include "shared/sprite_source.h"
#include "town/player/state.h"
#include "town/person/kewne/player_position_history.h"
#include "shared/pad_state.h"
#include "shared/game_state.h"

#define SLOTS_CREDIT 100
#include "town/minigame/slot_machine_play.h"

/* Turn the newly allocated node into a collectible coin. */
static __inline__ void init_slot_coin(ObjectNodeHeader *coin, SlotMachineBody *machine, ObjectPosition *position,
                                      s16 *coin_counts, const u8 *interaction_script) {
    SlotPayoutBody *payout_state;
    SpriteFrameState *coin_sprite;
    SpriteSourceEntry *sprite_data;

    coin->update_callback = update_slot_payout_coin;
    launch_slot_coin(coin, position);
    payout_state = NODE_BODY(coin);
    register_node(coin, project_sprite_chain);

    coin_sprite = coin->sprite;
    coin_sprite->scale_x = coin_sprite->scale_y = ONE;

    /* Drop the largest remaining denomination first. */
    if (coin_counts[SLOTS_HUNDREDS] != 0) {
        coin_counts[SLOTS_HUNDREDS]--;
        payout_state->place = SLOTS_HUNDREDS;
    } else if (coin_counts[SLOTS_TENS] != 0) {
        coin_counts[SLOTS_TENS]--;
        payout_state->place = SLOTS_TENS;
        coin_sprite->clut -= SLOTS_COIN_CLUT_STEP;
    } else if (coin_counts[SLOTS_ONES] != 0) {
        /* BYTES: A direct += selects the same palette but shifts jump targets. */
        u16 *clut = &coin_sprite->clut;

        coin_counts[SLOTS_ONES]--;
        payout_state->place = SLOTS_ONES;
        *clut += SLOTS_COIN_CLUT_STEP;
    }

    sprite_data = bouncing_pickup_frames;
    coin_sprite->frame_entry = sprite_data;
    coin_sprite->source = sprite_data->source;
    coin_sprite->frame_index = 0;
    coin_sprite->frame_ticks = 0;
    coin_sprite->color.word = COLOR_NEUTRAL;

    payout_state->machine = machine;
    payout_state->interaction_script = interaction_script;
    init_scene_node_mode_1(&payout_state->scene, coin->position, minigame_pickup_bounds);
}

/* Take a bet, score the stopped reels and release the winnings as pickups.
 * Cross starts the spin and stops one reel per press. Circle cancels the bet. */
void process_slot_machine_state(SlotMachineBody *machine, ObjectPosition *position) {
    GameWork *input = &g_game_work;
    const u8 *interaction_script = slot_machine_empty_interaction_script;

    /* BYTES: Splitting these locals by phase puts the same values in different registers. */
    s32 index_or_payout;
    s32 height_row_or_sum;
    ObjectNodeHeader *jackpot_or_coin;

    /* Follow the surface during betting, closing and play. */
    if (machine->state >= SLOTS_BET && machine->state <= SLOTS_SPIN) {
        ObjectPosition *player_position = &view_reference_entity;

        height_row_or_sum = query_ground_height(player_position);
        if (height_row_or_sum > 0) {
            player_position->z.v = WORLD_UNITS(-18);
            query_ground_height(player_position);
        } else {
            s16 current_z = player_position->z.w.i;

            /* Subtract half the gap from the target height, preserving the fractional Z. */
            index_or_payout = (height_row_or_sum - current_z) >> 1;
            player_position->z.w.i = height_row_or_sum - index_or_payout;
        }
    }

    switch (machine->state) {
    case SLOTS_RESET:
        machine->win_flags = 0;
        machine->bet = SLOTS_NO_BET;
        return_town_player_to_standing();
        machine->state = SLOTS_WAIT_FOR_PLAYER;
    /* fallthrough */
    case SLOTS_WAIT_FOR_PLAYER:
        /* Reserve the first credit on contact with the machine trigger. */
        if (GAME_STATE->town_money < SLOTS_CREDIT) {
            return;
        }
        if (test_three_axis_box_overlap(slot_machine_trigger_bounds, position) == 0) {
            return;
        }
        SD_Call(AUDIO_PLACE_BET);
        slot_bet_display_object = create_floating_number_widget(NULL, -80, 64);
        town_player_record.facing = 0;
        stop_scene_player_and_defer_action_setup();
        GAME_STATE->town_money -= SLOTS_CREDIT;
        machine->bet = SLOTS_MIN_BET;
        machine->ticks_or_reel_index = SLOTS_REPEAT_DELAY;
        machine->state = SLOTS_BET;
        return;

    case SLOTS_BET:
        /* Up and Down share one repeat delay. Releasing both restarts it. */
        update_slot_bet_repeat(machine, input->controller.held);
        if (((input->controller.pressed & PAD_UP) ||
             ((input->controller.held & PAD_UP) && machine->ticks_or_reel_index <= 0)) &&
            machine->bet < SLOTS_MAX_BET) {
            SD_Call(AUDIO_CURSOR_MOVE);
            if (GAME_STATE->town_money < SLOTS_CREDIT) {
                return;
            }
            machine->bet++;
            GAME_STATE->town_money -= SLOTS_CREDIT;
            return;
        }

        if (((input->controller.pressed & PAD_DOWN) ||
             ((input->controller.held & PAD_DOWN) && machine->ticks_or_reel_index <= 0)) &&
            machine->bet > SLOTS_MIN_BET) {
            SD_Call(AUDIO_CURSOR_MOVE);
            GAME_STATE->town_money += SLOTS_CREDIT;
            machine->bet--;
            return;
        }

        if ((input->controller.pressed & PAD_CIRCLE) != 0) {
            begin_slot_close(machine);
            return;
        }

        if ((input->controller.pressed & PAD_CROSS) == 0 || machine->bet == SLOTS_NO_BET) {
            return;
        }
        SD_Call(AUDIO_SLOT_START);
        machine->ticks_or_reel_index = SLOTS_LEVER_DELAY;
        machine->state = SLOTS_PULL_LEVER;
        return;

    case SLOTS_CLOSE:
        /* Only a canceled bet still has a stake to refund. */
        if (--machine->ticks_or_reel_index > 0) {
            return;
        }
        GAME_STATE->town_money += machine->bet * SLOTS_CREDIT;
        set_advance_inner_value_callback(slot_bet_display_object);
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

    case SLOTS_SPIN: {
        s32 symbols[SLOTS_REELS][SLOTS_ROWS];
        s16 *digits;

        /* Accept at most one stop per press, with a pause between reels. */
        SD_Call(AUDIO_SLOT_SPIN);
        if (machine->stop_delay-- <= 0) {
            machine->stop_delay = 0;
        }
        if ((input->controller.pressed & PAD_CROSS) != 0 &&
            machine->stop_delay == 0) {
            SD_Call(AUDIO_SLOT_REEL_STOP);
            stop_next_slot_reel(machine);
        }

        /* The last stop fixes the symbols even while the reels still scroll into place. */
        if (machine->ticks_or_reel_index != SLOTS_REELS) {
            return;
        }
        machine->payout = 0;

        /* Read the three rows that count from each circular strip. */
        for (index_or_payout = SLOTS_REELS - 1; index_or_payout >= 0; index_or_payout--) {
            for (height_row_or_sum = SLOTS_ROWS - 1; height_row_or_sum >= 0; height_row_or_sum--) {
                symbols[index_or_payout][height_row_or_sum] =
                    slot_machine_column_tiles[index_or_payout][(height_row_or_sum +
                                                                machine->reels[index_or_payout]->body.strip_position) %
                                                               SLOTS_STRIP_LENGTH];
            }
        }

        /* Each credit adds a group of lines. All wins pay at the full bet. */
        for (index_or_payout = 0; index_or_payout < machine->bet; index_or_payout++) {
            const s16 *payouts = slot_machine_symbol_payouts;

            switch (index_or_payout) {
            case SLOTS_CENTER_ROW:
                score_slot_row(machine, payouts, symbols, SLOTS_LINE_MIDDLE, SLOT_MIDDLE_ROW);
                break;

            case SLOTS_OUTER_ROWS:
                score_slot_row(machine, payouts, symbols, SLOTS_LINE_ROW_0, SLOT_BOTTOM_ROW);
                score_slot_row(machine, payouts, symbols, SLOTS_LINE_ROW_2, SLOT_TOP_ROW);
                break;

            case SLOTS_DIAGONALS:
                score_slot_diagonal(machine, payouts, symbols,
                                    SLOTS_LINE_DIAGONAL_0, SLOT_BOTTOM_ROW, SLOT_MIDDLE_ROW, SLOT_TOP_ROW);
                score_slot_diagonal(machine, payouts, symbols,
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
            jackpot_or_coin = alloc_flagged_object_node(NODE_ANIMATION);
            if (jackpot_or_coin != NULL) {
                jackpot_or_coin->update_callback = cycle_slot_jackpot_palettes;
            }
        }

        /* The three low digits count coins worth 1, 10 and 100 credits. */
        digits = slot_payout_digits;
        index_or_payout = machine->payout / SLOTS_CREDIT;

        digits[SLOTS_ONES] = index_or_payout % 10;
        height_row_or_sum = digits[SLOTS_ONES];
        digits[SLOTS_TENS] = index_or_payout / 10 % 10;
        height_row_or_sum += digits[SLOTS_TENS];
        digits[SLOTS_HUNDREDS] = index_or_payout / 100 % 10;
        height_row_or_sum += digits[SLOTS_HUNDREDS];

        change_slot_coins(digits, height_row_or_sum);
        machine->ticks_or_reel_index = 0;
        machine->state = SLOTS_PAY_OUT;
        return;
    }

    case SLOTS_PAY_OUT: {
        s16 *coin_counts;

        /* Restore the player action on tick nine, independently of the coin interval. */
        machine->ticks_or_reel_index++;
        if (machine->ticks_or_reel_index == SLOTS_RESUME_TICK) {
            return_town_player_to_standing();
        }
        if ((machine->ticks_or_reel_index & (SLOTS_COIN_INTERVAL - 1)) != 0) {
            return;
        }

        /* Close only after an interval in which no pickup set the live bit. */
        coin_counts = slot_payout_digits;
        if (coin_counts[SLOTS_ONES] + coin_counts[SLOTS_TENS] + coin_counts[SLOTS_HUNDREDS] == 0) {
            if ((machine->win_flags & SLOTS_COIN_ALIVE) == 0) {
                machine->bet = SLOTS_NO_BET;
                set_advance_inner_value_callback(slot_bet_display_object);
                begin_slot_close(machine);
            }
            /* Every live pickup sets this bit again on its next update. */
            machine->win_flags &= ~SLOTS_COIN_ALIVE;
            return;
        }

        jackpot_or_coin = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        if (jackpot_or_coin == NULL) {
            return;
        }
        init_slot_coin(jackpot_or_coin, machine, position, coin_counts, interaction_script);
        return;
    }
    }
}
