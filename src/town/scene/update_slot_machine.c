#include "town/scene/collection.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"

#define COUNT_VALUE (scene_value_total)
#define COUNT_STORE(x) (scene_value_total = (x))
#define COUNT_RELOAD (scene_value_total)
#define DIGIT0 (slot_machine_payout_digits[0])
#define DIGIT1 (slot_machine_payout_digits[1])
#define DIGIT2 (slot_machine_payout_digits[2])

#include "town/scene/value_total_data.h"
extern u8 D_8012F130[0x20];
extern u16 D_801328F8[];
extern u8 D_80526704[];
extern u8 D_80530154[];
extern u8 falling_object_update_address[];

typedef struct S_func_80811C54_2 {
    u8 pad_00[8];
    u32 unk_08;
    u8 pad_0C[4];
    u32 unk_10;
} S_func_80811C54_2;


/* Updates slot machine bets, reels, winning lines, and payout effects. */
void update_slot_machine(SlotMachineBody *self, ObjectPosition *position)
{
    S_func_80811C54_2 *input;
    u8 *effect_config;
    register SlotPayoutBody *payout_body;
    s32 state_or_buttons;
    s32 symbol_index;
    s32 scan_index;
    s32 row_or_digit_sum;
    s16 *payout_digits;
    s32 bet_state;
    ObjectNodeHeader *effect_obj;

    input = (S_func_80811C54_2 *)D_8012F130;
    state_or_buttons = self->state;
    effect_config = D_80526704;
    if ((u32)state_or_buttons >= 8U) {
        return;
    }
    switch (state_or_buttons) {
    case 0:
        self->win_flags = 0;
        self->bet = 0;
        func_802441A4(input);
        bet_state = 1;
        self->state = bet_state;
    case 1:
        if (COUNT_VALUE < 1000U) {
            return;
        }
        if (func_80252550(D_80530154, position) == 0) {
            return;
        }
        slot_machine_bet_effect[0] = func_80232868(0, -80, 64);
        D_801328F8[0] = 0;
        func_80244588();
        COUNT_STORE(COUNT_VALUE - 1000);
        *(u16 *)((u8 *)self + 0x64) = 1; /* BYTES: as a member store it is reordered against the coin total update */
        *(u16 *)((u8 *)self + 0x5E) = 5; /* BYTES: as a member store it is reordered against the coin total update */
        *(s16 *)((u8 *)self + 0x5C) = 2; /* BYTES: as a member store it is reordered against the coin total update */
        return;

    case 2:
        if (input->unk_08 & 0x5000) {
            u16 ticks_left = self->ticks;
            self->ticks = ticks_left - 1;
            if ((s16)ticks_left < 0) {
                self->ticks = 0;
            }
        } else {
            self->ticks = 5;
        }

        if ((input->unk_10 & 0x1000) ||
            ((input->unk_08 & 0x1000) &&
             (self->ticks <= 0))) {
            if (self->bet < 3U) {
                if (COUNT_VALUE < 1000U) {
                    return;
                }
                ++*(u16 *)((u8 *)self + 0x64); /* BYTES: as a member store it is reordered against the coin total update */
                {
                    u32 *balance = &scene_value_total;
                    COUNT_STORE(*balance - 1000);
                }
                return;
            }
        }

        if ((input->unk_10 & 0x4000) ||
            ((input->unk_08 & 0x4000) &&
             (self->ticks <= 0))) {
            if (self->bet >= 2U) {
                COUNT_STORE(COUNT_VALUE + 1000);
                (*(u16 *)((u8 *)self + 0x64))--; /* BYTES: as a member store it is reordered against the coin total update */
                return;
            }
        }

        {
            state_or_buttons = input->unk_10;
            if (state_or_buttons & 0x40) {
                self->ticks = 10;
                self->state = 3;
                return;
            }
            if (!(state_or_buttons & 0x20) || self->bet == 0) {
                return;
            }
            self->ticks = 20;
            self->state = 4;
            return;
        }

    case 3:
    {
        s32 ticks_left = (u16)self->ticks - 1;
        self->ticks = ticks_left;
        if ((s16)ticks_left > 0) {
            return;
        }
        COUNT_STORE(COUNT_VALUE + (s32)self->bet * 1000);
        func_80232A08(slot_machine_bet_effect[0]);
        self->state = 0;
        return;
    }

    case 4:
    {
        s32 ticks_left = (u16)self->ticks - 1;
        self->ticks = ticks_left;
        if ((s16)ticks_left > 0) {
            return;
        }
        {
            scan_index = 2;
            symbol_index = 2;
            do {
                SlotReelBody *reel = NODE_BODY(self->reels[scan_index]);
                reel->state = symbol_index;
                scan_index--;
            } while (scan_index >= 0);
        }
        self->state = 5;
        return;
    }

    case 5:
    {
        s16 reel_index = self->ticks;
        SlotReelBody *reel = NODE_BODY(self->reels[reel_index]);
        if (reel->state != 3) {
            return;
        }
        self->state = 6;
        self->stop_delay = 0;
        return;
    }

    case 6:
    {
        u16 ticks_left = self->stop_delay;
        self->stop_delay = ticks_left - 1;
        if ((s16)ticks_left <= 0) {
            self->stop_delay = 0;
        }
    }

        if ((input->unk_10 & 0x20) &&
            self->stop_delay == 0) {
            s16 reel_index = self->ticks;
            SlotReelBody *reel = NODE_BODY(self->reels[reel_index]);
            reel->state = 4;
            self->stop_delay = 10;
            self->ticks = self->ticks + 1;
        }

        if (self->ticks != 3) {
            return;
        }
        self->payout = 0;
        {
                                    /* Padding preserves the retail stack frame, including a dead spill slot. */
            struct MatrixFrame {
                s32 pad[22];
                s32 values[9];
                s32 tailpad[1];
            } matrix_frame;
            unsigned long reel_slot_base;
            unsigned long strip_base;
            unsigned long matrix_cursor;
            unsigned long reel_slot;
            s16 *payout_table;
            s32 bet_count;

            scan_index = 2;
            /* The terminal decrements update integer cursors only. */
            reel_slot_base = (unsigned long)self + 2 * sizeof(self->reels[0]);
            strip_base = (unsigned long)slot_machine_symbol_strips[2];
            matrix_cursor = (unsigned long)&matrix_frame + 24;
            row_or_digit_sum = 2;

matrix_outer:
            {
                u8 *reel_strip;
                unsigned long symbol_dst;
                SlotReelBody *reel;
                row_or_digit_sum = 2;
                reel_strip = (u8 *)strip_base;
                reel_slot = reel_slot_base;
                symbol_dst = matrix_cursor + 96;
                do {
                    {
                        reel = NODE_BODY(*(ObjectNodeHeader **)(reel_slot + ((unsigned long)self->reels - (unsigned long)self)));
                        symbol_index = reel->symbol;
                                                                        /* These no-ops preserve loop placement and register allocation. */
                        symbol_index = symbol_index * 3 - symbol_index - symbol_index;
                        symbol_index = symbol_index * 3 - symbol_index - symbol_index;
                        symbol_index = symbol_index * 3 - symbol_index - symbol_index;
                        symbol_index = symbol_index * 3 - symbol_index - symbol_index;
                        symbol_index = symbol_index * 3 - symbol_index - symbol_index;
                        symbol_index = symbol_index * 3 - symbol_index - symbol_index;
                        symbol_index = symbol_index * 3 - symbol_index - symbol_index;
                        symbol_index = symbol_index * 3 - symbol_index - symbol_index;
                        symbol_index = symbol_index * 3 - symbol_index - symbol_index;
                                                                        /* Keep this expression together to preserve temporary register allocation. */
                        *(s32 *)symbol_dst = reel_strip[(row_or_digit_sum + symbol_index) % 12];
                        symbol_dst -= sizeof(s32);
                        row_or_digit_sum--;
                    }
                } while (row_or_digit_sum >= 0);
                reel_slot_base -= sizeof(self->reels[0]);
                strip_base -= sizeof(slot_machine_symbol_strips[0]);
                matrix_cursor -= 4;
                scan_index--;
                matrix_cursor -= 8;
            }
            if (scan_index >= 0) {
                goto matrix_outer;
            }

            bet_count = self->bet;
            {
                                                /* This zero seed preserves reel_slot's reference count and a dead spill slot. */
                s32 slot_offset = reel_slot - (unsigned long)self;
                scan_index = slot_offset * 3 - slot_offset - slot_offset - slot_offset;
                if (bet_count > 0) {
                    payout_table = slot_machine_payout_multipliers;
                    do {
                        switch (scan_index) {
                        case 0:
                        {
                            u16 win_flags;
                            if (matrix_frame.values[1] != matrix_frame.values[4] ||
                                matrix_frame.values[1] != matrix_frame.values[7]) {
                                break;
                            }
                            {
                                s32 symbol = matrix_frame.values[1];
                                s32 base_payout = (s32)payout_table[symbol] * 1000;
                                win_flags = self->win_flags;
                                self->win_flags = win_flags | 4;
                                {
                                    register s32 line_payout =
                                        (s32)self->bet * base_payout;
                                    self->payout =
                                        line_payout + self->payout;
                                }
                            }
                            if (matrix_frame.values[4] == 0) {
                                u16 jackpot_flags = win_flags | 5;
                                self->win_flags = jackpot_flags;
                            }
                            break;
                        }
                        case 1:
                            if (matrix_frame.values[0] == matrix_frame.values[3] &&
                                matrix_frame.values[0] == matrix_frame.values[6]) {
                                self->win_flags |= 0x10;
                                {
                                    s32 symbol = matrix_frame.values[0];
                                    s32 base_payout = (s32)payout_table[symbol] * 1000;
                                    s32 line_payout =
                                        (s32)self->bet * base_payout;
                                    self->payout =
                                        line_payout + self->payout;
                                }
                                if (matrix_frame.values[0] == 0) {
                                    self->win_flags |= 1;
                                }
                            }
                            if (matrix_frame.values[2] != matrix_frame.values[5] ||
                                matrix_frame.values[2] != matrix_frame.values[8]) {
                                break;
                            }
                            self->win_flags |= 8;
                            {
                                s32 symbol = matrix_frame.values[8];
                                s32 base_payout = (s32)payout_table[symbol] * 1000;
                                s32 line_payout =
                                    (s32)self->bet * base_payout;
                                self->payout =
                                        line_payout + self->payout;
                            }
                            if (matrix_frame.values[8] == 0) {
                                self->win_flags |= 1;
                            }
                            break;
                        case 2:
                            if (matrix_frame.values[0] == matrix_frame.values[4] &&
                                matrix_frame.values[8] == matrix_frame.values[0]) {
                                self->win_flags |= 0x40;
                                {
                                    s32 symbol = matrix_frame.values[4];
                                    s32 base_payout = (s32)payout_table[symbol] * 1000;
                                    s32 line_payout =
                                        (s32)self->bet * base_payout;
                                    self->payout =
                                        line_payout + self->payout;
                                }
                                if (matrix_frame.values[4] == 0) {
                                    self->win_flags |= 1;
                                }
                            }
                            if (matrix_frame.values[2] != matrix_frame.values[4] ||
                                matrix_frame.values[6] != matrix_frame.values[2]) {
                                break;
                            }
                            self->win_flags |= 0x20;
                            {
                                s32 symbol = matrix_frame.values[4];
                                s32 base_payout = (s32)payout_table[symbol] * 1000;
                                s32 line_payout =
                                    (s32)self->bet * base_payout;
                                self->payout =
                                    line_payout + self->payout;
                            }
                            if (matrix_frame.values[4] == 0) {
                                self->win_flags |= 1;
                            }
                            break;
                        }
                        scan_index++;
                    } while (scan_index < self->bet);
                }
            }
        }

        if (self->payout == 0) {
            self->ticks = 10;
            self->bet = 0;
            self->state = 3;
            return;
        }

        if (self->win_flags & 1) {
            effect_obj = func_800373DC(0x100);
            if (effect_obj != 0) {
                effect_obj->update_callback = D_8052DC78;
            }
        }

        {
            s32 payout = self->payout;
            s32 payout_tens = (scan_index = payout / 1000) / 10;
            s32 hundreds = payout_tens / 10;
            s32 ones = scan_index - payout_tens * 10;
            s32 tens = payout_tens;
            s32 ones_shift_or_split = (tens -= hundreds * 10, ones << 16);
            s16 narrow_tens = (row_or_digit_sum = ones_shift_or_split >> 16, (s16)tens);
            s32 signed_tens = narrow_tens;
            s32 signed_hundreds;
            s32 hundreds_shift;
            s16 *digits = slot_machine_payout_digits;
            row_or_digit_sum += signed_tens;
            hundreds = hundreds % 10;
            hundreds_shift = hundreds << 16;
            payout = hundreds_shift >> 16;
            signed_hundreds = payout;
            row_or_digit_sum += signed_hundreds;

            digits[0] = ones;
            DIGIT1 = narrow_tens;
            DIGIT2 = hundreds;
            ones_shift_or_split = (row_or_digit_sum < 10);
            if (ones_shift_or_split) {
                if (signed_hundreds > 0) {
                    s32 remaining_hundreds = hundreds - 1;
                    row_or_digit_sum += 9;
                    DIGIT2 = remaining_hundreds;
                    DIGIT1 = narrow_tens + 10;
                } else if (narrow_tens > 0) {
                    row_or_digit_sum += 9;
                    DIGIT1 = narrow_tens - 1;
                    digits[0] = ones + 10;
                }
            }
            self->ticks = 0;
            self->state = 7;
            return;
        }

    case 7:
    {
        self->ticks++;
        if (self->ticks == 9) {
            func_802441A4(input);
        }
        if (self->ticks & 3) {
            return;
        }
    }

        payout_digits = slot_machine_payout_digits;
        {
            s32 hundreds_left = DIGIT2;
            if ((s32)payout_digits[0] + DIGIT1 + hundreds_left == 0) {
                if (!(self->win_flags & 2)) {
                    void *bet_effect = slot_machine_bet_effect[0];
                    self->bet = 0;
                    func_80232A08(bet_effect);
                    self->ticks = 10;
                    self->state = 3;
                }
                self->win_flags &= 0xFFFD;
                return;
            }
        }

        {
            ObjectPosition *motion;
            SpriteFrameState *sprite;
            s32 tint;
            s32 sprite_offset;

            effect_obj = func_800373DC(0x136);

            if (effect_obj == 0) {
                return;
            }
            effect_obj->update_callback = D_8052D770;
            effect_obj->position->x.v =
                position->x.v + (s32)0xFEC00000;
            effect_obj->position->y.v =
                position->y.v + (s32)0xFFC00000;
            effect_obj->position->z.v =
                position->z.v + (s32)0xFFC00000;
            motion = effect_obj->position;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            effect_obj->position->velocity_z.v = 0x40000;
            payout_body = NODE_BODY(effect_obj);
            func_8003BC18(effect_obj, score_sprite_draw_callback_address);
            sprite = effect_obj->sprite;
            sprite->scale_y = 0x1000;
            sprite->scale_x = 0x1000;

            if (DIGIT2 != 0) {
                DIGIT2--;
                payout_body->place = 2;
            } else if (DIGIT1 != 0) {
                DIGIT1--;
                payout_body->place = 1;
                sprite_offset = sprite->clut - 5;
                sprite->clut = sprite_offset;
            } else if (DIGIT0 != 0) {
                DIGIT0--;
                payout_body->place = 0;
                sprite_offset = sprite->clut + 5;
                sprite->clut = sprite_offset;
            }

            tint = 0x00808080;
            sprite->frame_entry = score_sprite_handler_address;
            sprite->source = score_sprite_initial_value[0];
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->color.word = tint;
            payout_body->machine = self;
            payout_body->mode_data = effect_config;
            func_8023FA58(payout_body->mode_record, effect_obj->position, falling_object_update_address);
        }
    }

    return;
}
