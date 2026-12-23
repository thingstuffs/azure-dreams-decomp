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
extern const u8 devkit_slot_machine_empty_interaction_script[];
extern u8 devkit_slot_machine_trigger_bounds[24];

/* Updates slot machine bets, reels, winning lines, and payout effects. */
void update_slot_machine(SlotMachineBody *self, ObjectPosition *position)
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
    case 0:
        self->win_flags = 0;
        self->bet = 0;
        initialize_town_context_action_802441A4(input);
        bet_state = 1;
        self->state = bet_state;
    /* fallthrough */
    case 1:
        if (COUNT_VALUE < 1000U) {
            return;
        }
        if (test_three_axis_box_overlap_80252550(devkit_slot_machine_trigger_bounds, position) == 0) {
            return;
        }
        slot_machine_bet_effect[0] = create_floating_number_widget_80232868(0, -80, 64);
        devkit_player_record.angle = 0;
        stop_scene_player_and_defer_action_setup_80244588();
        COUNT_STORE(COUNT_VALUE - 1000);
        bet = &self->bet;
        *bet = 1;
        ticks = &self->ticks;
        *ticks = 5;
        state = &self->state;
        *state = 2;
        return;

    case 2:
        if (input->buttons & 0x5000) {
            u16 ticks_left = self->ticks--;
            if ((s16)ticks_left < 0) {
                self->ticks = 0;
            }
        } else {
            self->ticks = 5;
        }

        if ((input->pressed_buttons & 0x1000) ||
            ((input->buttons & 0x1000) &&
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

        if ((input->pressed_buttons & 0x4000) ||
            ((input->buttons & 0x4000) &&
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
        s32 ticks_left = --self->ticks;
        if (ticks_left > 0) {
            return;
        }
        COUNT_STORE(COUNT_VALUE + self->bet * 1000);
        set_advance_inner_value_callback_80232A08(slot_machine_bet_effect[0]);
        self->state = 0;
        return;
    }

    case 4:
    {
        s32 ticks_left = --self->ticks;
        if (ticks_left > 0) {
            return;
        }
        {
            scan_index = 2;
            symbol_index = 2;
            while (scan_index >= 0) {
                SlotReelBody *reel = NODE_BODY(self->reels[scan_index]);
                reel->state = symbol_index;
                scan_index--;
            }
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
        u16 ticks_left = self->stop_delay--;
        if ((s16)ticks_left <= 0) {
            self->stop_delay = 0;
        }
    }

        if ((input->pressed_buttons & 0x20) &&
            self->stop_delay == 0) {
            s16 reel_index = self->ticks;
            SlotReelBody *reel = NODE_BODY(self->reels[reel_index]);
            reel->state = 4;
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
                        [(row_or_digit_sum + ((SlotReelBody *)NODE_BODY(self->reels[scan_index]))->symbol) % 12];
                }
            }

            for (scan_index = 0; scan_index < self->bet; scan_index++) {
                switch (scan_index) {
                case 0:
                    if (matrix_frame.values[0][1] == matrix_frame.values[1][1] && matrix_frame.values[0][1] == matrix_frame.values[2][1]) {
                        line_payout = slot_machine_payout_multipliers[matrix_frame.values[0][1]] * 1000;
                        win_flags = self->win_flags;
                        self->win_flags = win_flags | 4;
                        self->payout += self->bet * line_payout;
                        if (matrix_frame.values[1][1] == 0) {
                            self->win_flags = win_flags | 5;
                        }
                    }
                    break;
                case 1:
                    if (matrix_frame.values[0][0] == matrix_frame.values[1][0] && matrix_frame.values[0][0] == matrix_frame.values[2][0]) {
                        self->win_flags |= 0x10;
                        line_payout = slot_machine_payout_multipliers[matrix_frame.values[0][0]] * 1000;
                        self->payout += self->bet * line_payout;
                        if (matrix_frame.values[0][0] == 0) {
                            self->win_flags |= 1;
                        }
                    }
                    if (matrix_frame.values[0][2] == matrix_frame.values[1][2] && matrix_frame.values[0][2] == matrix_frame.values[2][2]) {
                        self->win_flags |= 8;
                        line_payout = slot_machine_payout_multipliers[matrix_frame.values[2][2]] * 1000;
                        self->payout += self->bet * line_payout;
                        if (matrix_frame.values[2][2] == 0) {
                            self->win_flags |= 1;
                        }
                    }
                    break;
                case 2:
                    if (matrix_frame.values[0][0] == matrix_frame.values[1][1] && matrix_frame.values[2][2] == matrix_frame.values[0][0]) {
                        self->win_flags |= 0x40;
                        line_payout = slot_machine_payout_multipliers[matrix_frame.values[1][1]] * 1000;
                        self->payout += self->bet * line_payout;
                        if (matrix_frame.values[1][1] == 0) {
                            self->win_flags |= 1;
                        }
                    }
                    if (matrix_frame.values[0][2] == matrix_frame.values[1][1] && matrix_frame.values[2][0] == matrix_frame.values[0][2]) {
                        self->win_flags |= 0x20;
                        line_payout = slot_machine_payout_multipliers[matrix_frame.values[1][1]] * 1000;
                        self->payout += self->bet * line_payout;
                        if (matrix_frame.values[1][1] == 0) {
                            self->win_flags |= 1;
                        }
                    }
                    break;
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
            effect_obj = allocate_flagged_object_node_800373DC(0x100);
            if (effect_obj != 0) {
                effect_obj->update_callback = animate_image_strips_signal_completion;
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
            self->state = 7;
            return;
        }

    case 7:
    {
        self->ticks++;
        if (self->ticks == 9) {
            initialize_town_context_action_802441A4(input);
        }
        if (self->ticks & 3) {
            return;
        }
    }

        payout_digits = slot_machine_payout_digits;
        {
            s32 hundreds_left = DIGIT2;
            if (payout_digits[0] + DIGIT1 + hundreds_left == 0) {
                if (!(self->win_flags & 2)) {
                    void *bet_effect = slot_machine_bet_effect[0];
                    self->bet = 0;
                    set_advance_inner_value_callback_80232A08(bet_effect);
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

            effect_obj = allocate_flagged_object_node_800373DC(0x136);

            if (effect_obj == 0) {
                return;
            }
            effect_obj->update_callback = step_falling_town_object;
            effect_obj->position->x.v =
                position->x.v + 0xFEC00000;
            effect_obj->position->y.v =
                position->y.v + 0xFFC00000;
            effect_obj->position->z.v =
                position->z.v + 0xFFC00000;
            motion = effect_obj->position;
            motion->velocity_x.v = motion->velocity_y.v = 0;
            effect_obj->position->velocity_z.v = 0x40000;
            payout_body = NODE_BODY(effect_obj);
            register_node_8003BC18(effect_obj, score_sprite_draw_callback_address);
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
            sprite->frame_entry = score_sprite_handler_address;
            sprite->source = score_sprite_initial_value[0];
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->color.word = tint;
            payout_body->machine = self;
            payout_body->interaction_script = interaction_script;
            func_8023FA58(payout_body->mode_record, effect_obj->position, falling_object_bounds);
        }
    }

}
