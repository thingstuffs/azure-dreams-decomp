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

#define COUNT_VALUE (scene_value_total)
#define COUNT_STORE(x) (scene_value_total = (x))
#define COUNT_RELOAD (scene_value_total)
#define DIGIT0 (slot_machine_payout_digits[0])
#define DIGIT1 (slot_machine_payout_digits[1])
#define DIGIT2 (slot_machine_payout_digits[2])

#include "town/scene/value_total_data.h"
#include "shared/pad_state.h"

/* Updates slot machine bets, reels, winning lines, and payout effects. */
void old_slots_update_machine(SlotMachineBody *self, ObjectPosition *position)
{
    DevkitGameWork *input;
    const u8 *interaction_script;
    SlotPayoutBody *payout_body;
    s32 state_or_buttons;
    s32 symbol_index;
    s32 scan_index;
    s32 row_or_digit_sum;
    s16 *payout_digits;
    s32 bet_state;
    ObjectNodeHeader *effect_obj;
    /* Field pointers: as member stores, the bet, timer and state writes move across the scalar coin total. */
    u16 *bet;
    s16 *ticks;
    s16 *state;

    input = &devkit_game_work;
    state_or_buttons = self->state;
    interaction_script = devkit_slot_machine_empty_interaction_script;
    if ((u32)state_or_buttons >= 8U) {
        return;
    }
    switch (state_or_buttons) {
    case SLOTS_RESET:
        self->win_flags = 0;
        self->bet = 0;
        initialize_town_context_action_802441A4();
        bet_state = SLOTS_WAIT_FOR_PLAYER;
        self->state = bet_state;
    /* fallthrough */
    case SLOTS_WAIT_FOR_PLAYER:
        if (COUNT_VALUE < 1000U) {
            return;
        }
        if (test_three_axis_box_overlap_80252550(devkit_slot_machine_trigger_bounds, position) == 0) {
            return;
        }
        slot_machine_bet_effect[0] = create_floating_number_widget_80232868(0, -80, 64);
        devkit_player_record.facing = 0;
        stop_scene_player_and_defer_action_setup_80244588();
        COUNT_STORE(COUNT_VALUE - 1000);
        bet = &self->bet;
        *bet = 1;
        ticks = &self->ticks;
        *ticks = 5;
        state = &self->state;
        *state = SLOTS_BET;
        return;

    case SLOTS_BET:
        if (input->buttons & (PAD_UP | PAD_DOWN)) {
            u16 ticks_left = self->ticks--;
            if ((s16)ticks_left < 0) {
                self->ticks = 0;
            }
        } else {
            self->ticks = 5;
        }

        if ((input->pressed_buttons & PAD_UP) ||
            ((input->buttons & PAD_UP) &&
             (self->ticks <= 0))) {
            if (self->bet < 3U) {
                if (COUNT_VALUE < 1000U) {
                    return;
                }
                bet = &self->bet;
                ++*bet;
                {
                    u32 *balance = &scene_value_total;
                    COUNT_STORE(*balance - 1000);
                }
                return;
            }
        }

        if ((input->pressed_buttons & PAD_DOWN) ||
            ((input->buttons & PAD_DOWN) &&
             (self->ticks <= 0))) {
            if (self->bet >= 2U) {
                COUNT_STORE(COUNT_VALUE + 1000);
                bet = &self->bet;
                (*bet)--;
                return;
            }
        }

        {
            state_or_buttons = input->pressed_buttons;
            if (state_or_buttons & PAD_CROSS) {
                self->ticks = 10;
                self->state = SLOTS_CLOSE;
                return;
            }
            if (!(state_or_buttons & PAD_CIRCLE) || self->bet == 0) {
                return;
            }
            self->ticks = 20;
            self->state = SLOTS_PULL_LEVER;
            return;
        }

    case SLOTS_CLOSE:
    {
        s32 ticks_left = --self->ticks;
        if (ticks_left > 0) {
            return;
        }
        COUNT_STORE(COUNT_VALUE + self->bet * 1000);
        set_advance_inner_value_callback_80232A08(slot_machine_bet_effect[0]);
        self->state = SLOTS_RESET;
        return;
    }

    case SLOTS_PULL_LEVER:
    {
        s32 ticks_left = --self->ticks;
        if (ticks_left > 0) {
            return;
        }
        {
            scan_index = 2;
            symbol_index = 2;
            while (scan_index >= 0) {
                SlotReelBody *reel = &self->reels[scan_index]->body;
                reel->state = symbol_index;
                scan_index--;
            }
        }
        self->state = SLOTS_SPIN_UP;
        return;
    }

    case SLOTS_SPIN_UP:
    {
        s16 reel_index = self->ticks;
        SlotReelBody *reel = &self->reels[reel_index]->body;
        if (reel->state != SLOT_REEL_SPINS) {
            return;
        }
        self->state = SLOTS_SPIN;
        self->stop_delay = 0;
        return;
    }

    case SLOTS_SPIN:
    {
        u16 ticks_left = self->stop_delay--;
        if ((s16)ticks_left <= 0) {
            self->stop_delay = 0;
        }
    }

        if ((input->pressed_buttons & PAD_CIRCLE) &&
            self->stop_delay == 0) {
            s16 reel_index = self->ticks;
            SlotReelBody *reel = &self->reels[reel_index]->body;
            reel->state = SLOT_REEL_STOPS;
            self->stop_delay = 10;
            self->ticks++;
        }

        if (self->ticks != 3) {
            return;
        }
        self->payout = 0;
        {
                                    /* The padding members are never used; without them the code does not match. */
            struct MatrixFrame {
                s32 pad[22];
                s32 values[3][3];
            } matrix_frame;
            u16 win_flags;
            s32 line_payout;

            for (scan_index = 2; scan_index >= 0; scan_index--) {
                for (row_or_digit_sum = 2; row_or_digit_sum >= 0; row_or_digit_sum--) {
                    matrix_frame.values[scan_index][row_or_digit_sum] = slot_machine_symbol_strips[scan_index]
                        [(row_or_digit_sum + self->reels[scan_index]->body.strip_position) % 12];
                }
            }

            for (scan_index = 0; scan_index < self->bet; scan_index++) {
                switch (scan_index) {
                case 0:
                    if (matrix_frame.values[0][1] == matrix_frame.values[1][1] && matrix_frame.values[0][1] == matrix_frame.values[2][1]) {
                        line_payout = slot_machine_payout_multipliers[matrix_frame.values[0][1]] * 1000;
                        win_flags = self->win_flags;
                        self->win_flags = win_flags | SLOTS_LINE_MIDDLE;
                        self->payout += self->bet * line_payout;
                        if (matrix_frame.values[1][1] == 0) {
                            self->win_flags = win_flags | (SLOTS_LINE_MIDDLE | SLOTS_JACKPOT);
                        }
                    }
                    break;
                case 1:
                    if (matrix_frame.values[0][0] == matrix_frame.values[1][0] && matrix_frame.values[0][0] == matrix_frame.values[2][0]) {
                        self->win_flags |= SLOTS_LINE_ROW_0;
                        line_payout = slot_machine_payout_multipliers[matrix_frame.values[0][0]] * 1000;
                        self->payout += self->bet * line_payout;
                        if (matrix_frame.values[0][0] == 0) {
                            self->win_flags |= SLOTS_JACKPOT;
                        }
                    }
                    if (matrix_frame.values[0][2] == matrix_frame.values[1][2] && matrix_frame.values[0][2] == matrix_frame.values[2][2]) {
                        self->win_flags |= SLOTS_LINE_ROW_2;
                        line_payout = slot_machine_payout_multipliers[matrix_frame.values[2][2]] * 1000;
                        self->payout += self->bet * line_payout;
                        if (matrix_frame.values[2][2] == 0) {
                            self->win_flags |= SLOTS_JACKPOT;
                        }
                    }
                    break;
                case 2:
                    if (matrix_frame.values[0][0] == matrix_frame.values[1][1] && matrix_frame.values[2][2] == matrix_frame.values[0][0]) {
                        self->win_flags |= SLOTS_LINE_DIAGONAL_0;
                        line_payout = slot_machine_payout_multipliers[matrix_frame.values[1][1]] * 1000;
                        self->payout += self->bet * line_payout;
                        if (matrix_frame.values[1][1] == 0) {
                            self->win_flags |= SLOTS_JACKPOT;
                        }
                    }
                    if (matrix_frame.values[0][2] == matrix_frame.values[1][1] && matrix_frame.values[2][0] == matrix_frame.values[0][2]) {
                        self->win_flags |= SLOTS_LINE_DIAGONAL_2;
                        line_payout = slot_machine_payout_multipliers[matrix_frame.values[1][1]] * 1000;
                        self->payout += self->bet * line_payout;
                        if (matrix_frame.values[1][1] == 0) {
                            self->win_flags |= SLOTS_JACKPOT;
                        }
                    }
                    break;
                }
            }
        }

        if (self->payout == 0) {
            self->ticks = 10;
            self->bet = 0;
            self->state = SLOTS_CLOSE;
            return;
        }

        if (self->win_flags & SLOTS_JACKPOT) {
            effect_obj = allocate_flagged_object_node_800373DC(NODE_ANIMATION);
            if (effect_obj != 0) {
                effect_obj->update_callback = old_slots_cycle_jackpot_palettes;
            }
        }

        {
            s16 ones;
            s16 tens;
            s16 hundreds;

            scan_index = self->payout / 1000;
            ones = scan_index % 10;
            row_or_digit_sum = ones;
            tens = scan_index / 10 % 10;
            row_or_digit_sum += tens;
            hundreds = scan_index / 100 % 10;
            row_or_digit_sum += hundreds;

            slot_machine_payout_digits[0] = ones;
            slot_machine_payout_digits[1] = tens;
            slot_machine_payout_digits[2] = hundreds;
            if (row_or_digit_sum < 10) {
                if (hundreds > 0) {
                    row_or_digit_sum += 9;
                    slot_machine_payout_digits[2] = hundreds - 1;
                    slot_machine_payout_digits[1] = tens + 10;
                } else if (tens > 0) {
                    row_or_digit_sum += 9;
                    slot_machine_payout_digits[1] = tens - 1;
                    slot_machine_payout_digits[0] = ones + 10;
                }
            }
            self->ticks = 0;
            self->state = SLOTS_PAY_OUT;
            return;
        }

    case 7:
    {
        self->ticks++;
        if (self->ticks == 9) {
            initialize_town_context_action_802441A4();
        }
        if (self->ticks & 3) {
            return;
        }
    }

        payout_digits = slot_machine_payout_digits;
        {
            s32 hundreds_left = DIGIT2;
            if (payout_digits[0] + DIGIT1 + hundreds_left == 0) {
                if (!(self->win_flags & SLOTS_COIN_ALIVE)) {
                    ObjectNodeHeader *bet_effect = slot_machine_bet_effect[0];
                    self->bet = 0;
                    set_advance_inner_value_callback_80232A08(bet_effect);
                    self->ticks = 10;
                    self->state = SLOTS_CLOSE;
                }
                self->win_flags &= ~SLOTS_COIN_ALIVE;
                return;
            }
        }

        {
            ObjectPosition *motion;
            SpriteFrameState *sprite;
            s32 tint;

            effect_obj = allocate_flagged_object_node_800373DC(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);

            if (effect_obj == 0) {
                return;
            }
            effect_obj->update_callback = old_slots_update_payout_object;
            effect_obj->position->x.v =
                position->x.v + 0xFEC00000;
            effect_obj->position->y.v =
                position->y.v + 0xFFC00000;
            effect_obj->position->z.v =
                position->z.v + 0xFFC00000;
            motion = effect_obj->position;
            motion->velocity_x.v = motion->velocity_y.v = 0;
            effect_obj->position->velocity_z.v = WORLD_UNITS(4);
            payout_body = NODE_BODY(effect_obj);
            register_node_8003BC18(effect_obj, project_sprite_chain_8003C558);
            sprite = effect_obj->sprite;
            sprite->scale_x = sprite->scale_y = ONE;

            if (DIGIT2 != 0) {
                DIGIT2--;
                payout_body->place = 2;
            } else if (DIGIT1 != 0) {
                DIGIT1--;
                payout_body->place = 1;
                sprite->clut -= 5;
            } else if (DIGIT0 != 0) {
                DIGIT0--;
                payout_body->place = 0;
                sprite->clut += 5;
            }

            tint = COLOR_NEUTRAL;
            sprite->frame_entry = old_coin_animation_frames;
            sprite->source = score_sprite_initial_value[0];
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->color.word = tint;
            payout_body->machine = self;
            payout_body->interaction_script = interaction_script;
            func_8023FA58(payout_body->scene, effect_obj->position, falling_object_bounds);
        }
    }

}
