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
#include "town/minigame/column_tiles_data.h"
#include "town/minigame/pickup_bounds_data.h"
#include "town/menu.h"
#include "town/player.h"
#include "town/data.h"
#include "town/scene.h"
#include "town/shop/display_objects.h"
#include "slus.h"
#include "shared/sprite_source.h"
#include "town/player/state.h"
#include "town/person/person_record_history_g00592.h"
#include "shared/pad_state.h"
#include "shared/game_state.h"




/* Updates slot machine bets, reel stops, winning lines, and coin payouts. */
void process_slot_machine_state(SlotMachineBody *state, ObjectPosition *position)
{
    GameWork *input = &g_game_work;
    const u8 *interaction_script;
    s32 index;
    s32 angle;
    s32 angle_delta;
    s32 work_value;
    s32 reel_mode;
    s32 symbols[3][3];
    ObjectNodeHeader *coin;
    s16 timer_2;
    s32 tens;
    s32 hundreds;
    s32 raw_units;
    s32 raw_tens;
    s32 raw_hundreds;
    s32 tens_digit;
    s32 hundreds_digit;
    s32 thousands_value;
    SpriteFrameState *glyph;
    SpriteSourceEntry *sprite_data;
    ObjectNodeHeader *payout_obj;
    ObjectPosition *primitive;
    SpriteFrameState *sprite;
    BouncingPickupAfterHitObject *payout_state;
    s16 *digits;

    interaction_script = slot_machine_empty_interaction_script;

    if (state->state >= SLOTS_BET && state->state <= SLOTS_SPIN) {
        ObjectPosition *angles = &view_reference_entity;

        angle = query_lowered_transform_position(angles);
        if (angle > 0) {
            angles->z.v = WORLD_UNITS(-18);
            angle = query_lowered_transform_position(angles);
        } else {
            s16 current_angle = angles->z.w.i;
            angle_delta = angle - current_angle;
            index = angle_delta >> 1;
            angle_delta = angle - index;
            angles->z.w.i = angle_delta;
        }
    }

    switch (state->state) {
    case SLOTS_RESET:
        state->win_flags = 0;
        state->bet = 0;
        initialize_town_context_action();
        state->state = SLOTS_WAIT_FOR_PLAYER;
    /* fallthrough */
    case SLOTS_WAIT_FOR_PLAYER:
        if (GAME_STATE->town_money < 100U) {
            return;
        }
        if (test_three_axis_box_overlap(slot_machine_trigger_bounds, position) == 0) {
            return;
        }
        SD_Call(AUDIO_PLACE_BET);
        slot_bet_display_object = create_floating_number_widget(0, -80, 64);
        scene_object_payload_alias.facing = 0;
        stop_scene_player_and_defer_action_setup();
        GAME_STATE->town_money -= 100;
        state->bet = 1;
        state->ticks = 5;
        state->state = SLOTS_BET;
        return;

    case SLOTS_BET:
        if ((input->buttons & (PAD_UP | PAD_DOWN)) != 0) {
            u16 timer = state->ticks--;
            if ((s16)timer < 0) {
                state->ticks = 0;
            }
        } else {
            state->ticks = 5;
        }

        if ((input->pressed_buttons & PAD_UP) != 0 ||
            ((input->buttons & PAD_UP) != 0 &&
             state->ticks <= 0)) {
            if (state->bet < 3) {
                SD_Call(AUDIO_CURSOR_MOVE);
                if (GAME_STATE->town_money < 100U) {
                    return;
                }
                state->bet++;
                GAME_STATE->town_money -= 100;
                return;
            }
        }

        if ((input->pressed_buttons & PAD_DOWN) != 0 ||
            ((input->buttons & PAD_DOWN) != 0 &&
             state->ticks <= 0)) {
            if (state->bet >= 2) {
                SD_Call(AUDIO_CURSOR_MOVE);
                GAME_STATE->town_money += 100;
                state->bet--;
                return;
            }
        }

        if ((input->pressed_buttons & PAD_CIRCLE) != 0) {
            state->ticks = 10;
            state->state = SLOTS_CLOSE;
            return;
        }

        if ((input->pressed_buttons & PAD_CROSS) == 0 ||
            state->bet == 0) {
            return;
        }
        SD_Call(AUDIO_SLOT_START);
        state->ticks = 20;
        state->state = SLOTS_PULL_LEVER;
        return;

    case SLOTS_CLOSE:
    {
        u16 timer = --state->ticks;
        if ((s16)timer > 0) {
            return;
        }
        GAME_STATE->town_money += state->bet * 100;
        set_advance_inner_value_callback(slot_bet_display_object);
        state->state = SLOTS_RESET;
        return;
    }

    case SLOTS_PULL_LEVER:
    {
        u16 timer = --state->ticks;
        if ((s16)timer > 0) {
            return;
        }
        index = 2;
        reel_mode = index;
        while (index >= 0) {
            SlotReelBody *reel = &state->reels[index]->body;
            index--;
            reel->state = reel_mode;
        }
        state->state = SLOTS_SPIN_UP;
        return;
    }

    case SLOTS_SPIN_UP:
    {
        s16 reel_index = state->ticks;
        SlotReelBody *reel = &state->reels[reel_index]->body;
        if (reel->state != SLOT_REEL_SPINS) {
            return;
        }
        state->state = SLOTS_SPIN;
        state->stop_delay = 0;
        return;
    }

    case SLOTS_SPIN:
        SD_Call(AUDIO_SLOT_SPIN);
        timer_2 = state->stop_delay--;
        if (timer_2 <= 0)
            state->stop_delay = 0;
        if ((input->pressed_buttons & PAD_CROSS) != 0 &&
            state->stop_delay == 0) {
            SlotReelBody *reel;
            SD_Call(AUDIO_SLOT_REEL_STOP);
            reel = &state->reels[state->ticks]->body;
            reel->state = SLOT_REEL_STOPS;
            state->stop_delay = 10;
            state->ticks++;
        }
        index = 2;
        if (state->ticks != 3) {
            return;
        }
        state->payout = 0;
        do {
            angle = 2;
            do {
                s32 *symbol_out = &symbols[index][angle];
                u8 *strip = slot_machine_column_tiles[index];
                SlotReelBody *reel = &state->reels[index]->body;

                *symbol_out = strip[(angle + reel->symbol) % 12];
            } while (--angle >= 0);
        } while (--index >= 0);

        index = 0;
        if (state->bet != 0) {
            s16 *payout_table = slot_machine_symbol_payouts;
            s16 *payouts = payout_table;
            do {
                s32 payout;
                s32 symbol_payout;
                s32 symbol;
                u16 flags;
                switch (index) {
                case 0:
                    if (symbols[0][1] == symbols[1][1] &&
                        symbols[0][1] == symbols[2][1]) {
                        symbol = symbols[0][1];
                        symbol_payout = payouts[symbol] * 100;
                        payout = state->bet * symbol_payout;
                        flags = state->win_flags;
                        state->win_flags = flags | SLOTS_LINE_MIDDLE;
                        state->payout += payout;
                        if (symbols[1][1] == 0) {
                            state->win_flags = flags | (SLOTS_LINE_MIDDLE | SLOTS_JACKPOT);
                        }
                    }
                    break;
                case 1:
                    if (symbols[0][0] == symbols[1][0] &&
                        symbols[0][0] == symbols[2][0]) {
                        state->win_flags |= SLOTS_LINE_ROW_0;
                        symbol = symbols[0][0];
                        symbol_payout = payouts[symbol] * 100;
                        payout = state->bet * symbol_payout;
                        state->payout += payout;
                        if (symbols[0][0] == 0) {
                            state->win_flags |= SLOTS_JACKPOT;
                        }
                    }
                    if (symbols[0][2] == symbols[1][2] &&
                        symbols[0][2] == symbols[2][2]) {
                        s32 bottom_symbol;

                        state->win_flags |= SLOTS_LINE_ROW_2;
                        symbol = symbols[2][2];
                        symbol_payout = payouts[symbol] * 100;
                        payout = state->bet * symbol_payout;
                        state->payout += payout;
                        bottom_symbol = symbols[2][2];
                        if (bottom_symbol == 0) {
                            state->win_flags |= SLOTS_JACKPOT;
                        }
                    }
                    break;
                case 2:
                    if (symbols[0][0] == symbols[1][1] &&
                        symbols[2][2] == symbols[0][0]) {
                        state->win_flags |= SLOTS_LINE_DIAGONAL_0;
                        symbol = symbols[1][1];
                        symbol_payout = payouts[symbol] * 100;
                        payout = state->bet * symbol_payout;
                        state->payout += payout;
                        if (symbols[1][1] == 0) {
                            state->win_flags |= SLOTS_JACKPOT;
                        }
                    }
                    if (symbols[0][2] == symbols[1][1] &&
                        symbols[2][0] == symbols[0][2]) {
                        state->win_flags |= SLOTS_LINE_DIAGONAL_2;
                        symbol = symbols[1][1];
                        symbol_payout = payouts[symbol] * 100;
                        payout = state->bet * symbol_payout;
                        state->payout += payout;
                        if (symbols[1][1] == 0) {
                            state->win_flags |= SLOTS_JACKPOT;
                        }
                    }
                    break;
                }
                index++;
            } while (index < state->bet);
        }
        if (state->payout == 0) {
            state->ticks = 10;
            state->bet = 0;
            state->state = SLOTS_CLOSE;
            return;
        }

        if ((state->win_flags & SLOTS_JACKPOT) != 0) {
            coin = allocate_flagged_object_node(NODE_ANIMATION);
            if (coin != NULL) {
                coin->update_callback = update_minigame_image_animation;
            }
        }

        work_value = state->payout;
        index = work_value / 100;
        tens = index / 10;
        angle_delta = tens * 10;
        raw_units = index - angle_delta;
        angle_delta = raw_units << 16;
        angle = angle_delta >> 16;
        hundreds = tens / 10;
        angle_delta = hundreds * 10;
        raw_tens = tens - angle_delta;
        tens_digit = (s16)raw_tens;
        angle += tens_digit;
        thousands_value = (hundreds / 10) * 10;
        raw_hundreds = hundreds - thousands_value;
        hundreds_digit = (s16)raw_hundreds;
        slot_payout_digits[0] = raw_units;
        slot_payout_digits[1] = raw_tens;
        slot_payout_digits[2] = raw_hundreds;
        angle += hundreds_digit;
        angle_delta = angle < 10;
        if (angle_delta) {
            if (hundreds_digit > 0) {
                s32 adjusted = raw_hundreds - 1;
                slot_payout_digits[2] = adjusted;
                slot_payout_digits[1] = raw_tens + 10;
            } else if (tens_digit > 0) {
                s32 adjusted = raw_tens - 1;
                slot_payout_digits[1] = adjusted;
                adjusted = raw_units + 10;
                slot_payout_digits[0] = adjusted;
            }
        }
        state->ticks = 0;
        state->state = SLOTS_PAY_OUT;
        return;

    case SLOTS_PAY_OUT:
        state->ticks++;
        if (state->ticks == 9) {
            initialize_town_context_action();
        }
        if ((state->ticks & 3) != 0) {
            return;
        }
        digits = slot_payout_digits;
        if (digits[0] + digits[1] + digits[2] == 0) {
            if ((state->win_flags & SLOTS_COIN_ALIVE) == 0) {
                ObjectNodeHeader *bet_display = slot_bet_display_object;
                state->bet = 0;
                set_advance_inner_value_callback(bet_display);
                state->ticks = 10;
                state->state = SLOTS_CLOSE;
            }
            state->win_flags &= ~SLOTS_COIN_ALIVE;
            return;
        }

        coin = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        if (coin == NULL) {
            return;
        }
        payout_obj = coin;
        coin->update_callback = update_bouncing_pickup_after_hit;
        coin->position->x.v =
            position->x.v + 0xFEC00000;
        coin->position->y.v =
            position->y.v + 0xFFC00000;
        coin->position->z.v =
            position->z.v + 0xFFC00000;
        primitive = coin->position;
        primitive->velocity_x.v = primitive->velocity_y.v = 0;
        coin->position->velocity_z.v = WORLD_UNITS(4);
        payout_state = NODE_BODY(coin);
        register_node(payout_obj, project_sprite_chain);
        sprite = coin->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        if (digits[2] != 0) {
            digits[2]--;
            payout_state->denomination = 2;
        } else if (digits[1] != 0) {
            digits[1]--;
            payout_state->denomination = 1;
            sprite->clut -= 5;
        } else if (digits[0] != 0) {
            digits[0]--;
            payout_state->denomination = 0;
            {
                u16 *clut = &sprite->clut;

                *clut += 5;
            }
        }
        glyph = sprite;
        sprite_data = bouncing_pickup_frames;
        glyph->frame_entry = sprite_data;
        glyph->source = sprite_data->source;
        glyph->frame_index = 0;
        glyph->frame_ticks = 0;
        glyph->color.word = COLOR_NEUTRAL;
        payout_state->slot_state = state;
        payout_state->interaction_script = interaction_script;
        init_scene_node_mode_1(&payout_state->scene, coin->position, minigame_pickup_bounds);
    }
}
