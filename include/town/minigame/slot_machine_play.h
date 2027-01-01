#ifndef TOWN_MINIGAME_SLOT_MACHINE_PLAY_H
#define TOWN_MINIGAME_SLOT_MACHINE_PLAY_H

/* The routines the two slot machine controllers share. Define SLOTS_CREDIT before including. */

#include "town/scene.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/pad_buttons.h"
#include "town/minigame/column_tiles_data.h"

enum {
    SLOTS_REELS = 3,
    SLOTS_STRIP_LENGTH = 12,
    SLOTS_JACKPOT_SYMBOL = 0,

    SLOTS_REPEAT_DELAY = 5,
    SLOTS_CLOSE_DELAY = 10,
    SLOTS_LEVER_DELAY = 20,
    SLOTS_STOP_DELAY = 10,
    SLOTS_RESUME_TICK = 9,
    SLOTS_COIN_INTERVAL = 4,
    SLOTS_COIN_CLUT_STEP = 5,
    SLOTS_CHANGE_THRESHOLD = 10
};

/* Each extra credit enables another group of lines. */
enum SlotLineGroup {
    SLOTS_CENTER_ROW,
    SLOTS_OUTER_ROWS,
    SLOTS_DIAGONALS
};

/* The denomination stored in a pickup is its index in the coin counts. */
enum SlotCoinPlace {
    SLOTS_ONES,
    SLOTS_TENS,
    SLOTS_HUNDREDS
};

static __inline__ void update_slot_bet_repeat(SlotMachineBody *machine, u32 buttons) {
    if (buttons & (PAD_UP | PAD_DOWN)) {
        if (machine->ticks_or_reel_index-- < 0) {
            machine->ticks_or_reel_index = 0;
        }
    } else {
        machine->ticks_or_reel_index = SLOTS_REPEAT_DELAY;
    }
}

static __inline__ void begin_slot_close(SlotMachineBody *machine) {
    machine->ticks_or_reel_index = SLOTS_CLOSE_DELAY;
    machine->state = SLOTS_CLOSE;
}

/* During the spin, ticks_or_reel_index counts how many reels have received stop requests. */
static __inline__ void stop_next_slot_reel(SlotMachineBody *machine) {
    machine->reels[machine->ticks_or_reel_index]->body.state = SLOT_REEL_STOPS;
    machine->stop_delay = SLOTS_STOP_DELAY;
    machine->ticks_or_reel_index++;
}

static __inline__ void pay_slot_line(SlotMachineBody *machine, const s16 *payouts,
                                     const s32 symbols[][SLOTS_ROWS],
                                     s32 column, s32 row, u16 line) {
    s32 symbol_value;

    machine->win_flags |= line;
    symbol_value = payouts[symbols[column][row]] * SLOTS_CREDIT;
    machine->payout += machine->bet * symbol_value;
    if (symbols[column][row] == SLOTS_JACKPOT_SYMBOL) {
        machine->win_flags |= SLOTS_JACKPOT;
    }
}

static __inline__ void score_slot_row(SlotMachineBody *machine, const s16 *payouts,
                                      const s32 symbols[][SLOTS_ROWS], u16 line, s32 row) {
    if (symbols[SLOT_REEL_LEFT][row] != symbols[SLOT_REEL_CENTER][row] ||
        symbols[SLOT_REEL_LEFT][row] != symbols[SLOT_REEL_RIGHT][row]) {
        return;
    }

    /* BYTES: The common award sets the same bits but changes the middle row loads. */
    if (line == SLOTS_LINE_MIDDLE) {
        u16 flags;
        s32 line_value;
        s32 symbol_value;

        symbol_value = payouts[symbols[SLOT_REEL_LEFT][row]] * SLOTS_CREDIT;
        line_value = machine->bet * symbol_value;
        flags = machine->win_flags;
        machine->win_flags = flags | SLOTS_LINE_MIDDLE;
        machine->payout += line_value;
        if (symbols[SLOT_REEL_CENTER][row] == SLOTS_JACKPOT_SYMBOL) {
            machine->win_flags = flags | (SLOTS_LINE_MIDDLE | SLOTS_JACKPOT);
        }
        return;
    }

    /* BYTES: The reels match. Using the first reel for row 2 changes two loads. */
    pay_slot_line(machine, payouts, symbols, row, row, line);
}

/* The three row numbers follow the reels from left to right. */
static __inline__ void score_slot_diagonal(SlotMachineBody *machine, const s16 *payouts,
                                           const s32 symbols[][SLOTS_ROWS], u16 line,
                                           s32 left, s32 middle, s32 right) {
    if (symbols[SLOT_REEL_LEFT][left] == symbols[SLOT_REEL_CENTER][middle] &&
        symbols[SLOT_REEL_RIGHT][right] == symbols[SLOT_REEL_LEFT][left]) {
        pay_slot_line(machine, payouts, symbols, SLOT_REEL_CENTER, middle, line);
    }
}

/* If the prize has few coins, change one hundred into ten tens or, without hundreds, one ten into ten ones. */
static __inline__ void change_slot_coins(s16 *digits, s32 digit_sum) {
    if (digit_sum < SLOTS_CHANGE_THRESHOLD) {
        if (digits[SLOTS_HUNDREDS] > 0) {
            digits[SLOTS_HUNDREDS]--;
            digits[SLOTS_TENS] += 10;
        } else if (digits[SLOTS_TENS] > 0) {
            digits[SLOTS_TENS]--;
            digits[SLOTS_ONES] += 10;
        }
    }
}

static __inline__ void launch_slot_coin(ObjectNodeHeader *coin, const ObjectPosition *position) {
    ObjectPosition *coin_position;

    coin->position->x.v = position->x.v - WORLD_UNITS(320U);
    coin->position->y.v = position->y.v - WORLD_UNITS(64U);
    coin->position->z.v = position->z.v - WORLD_UNITS(64U);
    coin_position = coin->position;
    coin_position->velocity_x.v = coin_position->velocity_y.v = 0;
    coin->position->velocity_z.v = WORLD_UNITS(4);
}

#endif
