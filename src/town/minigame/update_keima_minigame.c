#include "shared/minigame_body.h"
#include "town/minigame/keima.h"
#include "sdk/abs.h"
#include "common.h"
#include "town/minigame/payout_data.h"
#include "town/minigame/keima_selection_mask_data.h"
#include "shared/entity_objects.h"
#include "shared/object_node.h"
#include "m2c_compat.h"
#include "slus.h"
#include "engine/runtime.h"
#include "town/person/effects.h"
#include "town/minigame.h"
#include "town/shop/object.h"

/* The record behind a minigame object node (node + 0x20) and the base record D_800834B8 (the node's record half).
 * Its +0x14..+0x22 halfwords use the separate shared MinigameBody layout. */


/* The minigame state: four parallel pointer arrays (object 0 is the base record, 1..3 the balls) and the stage timers. */

/* The same arrays walked with a stride of one pointer: the walker's rec/angle/node are its own index. */
typedef struct MinigameSlot {
    EntityRec *rec;
    u8 pad_04[0xC];
    s16 *angle;
    u8 pad_14[0x8];
    ObjectNodeHeader *node;
} MinigameSlot;


void func_80021120();   /* extern */
void func_80023E6C(s32 signed_position, s32 palette_index, struct KeimaState *settings, s32 field_28_value);   /* extern */
s32 rsin();                             /* extern */
s32 rcos();           /* extern */
s32 rand();                      /* extern */
#include "town/shop/display_objects.h"       /* extern */
extern s32 town_money;
extern u8 D_80022514[0x100];
extern ObjectNodeHeader *race_track_payout_widget;

typedef struct DialogArgs {
    s16 state;
    s16 delay;
    void *owner;
    s32 color;
    s16 x;
    s16 y;
    s16 width;
    s16 height;
    s16 tpage_mode;
    s16 flags;
    u8 unused[0x10];
} DialogArgs;


/* Updates the minigame state, pays out gold, and resolves object collisions. */
void update_race_track_minigame(KeimaState *game) {
    DialogArgs dialog_args;
    s32 motion_mode;
    s32 init_flags;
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
    s32 gold_total;
    s32 gold_remaining;
    ObjectNodeHeader *payout_handle;
    s32 winning_mask;
    s32 shuffle_value;
    s32 y_step;
    s32 other_y;
    ObjectPosition *fall_position;
    ObjectPosition *drop_position;
    ObjectNodeHeader *shuffle_object;
    s32 payout_amount;
    s32 payout_carry;
    s32 *payout_gold;
    s32 settle_timer_signed;
    ObjectNodeHeader *moving_object;
    s32 fall_random;
    s32 drop_random;
    s32 init_value;
    s32 object_index;
    s32 partner_index;
    s32 bounce_x;
    s32 forward_y_gap;
    s32 other_speed_y;
    s32 other_forward_y_gap;
    u16 settle_timer;
    u16 exit_timer;
    u16 start_timer;
    u16 fall_timer;
    u16 drop_timer;
    u16 result_timer;
    u16 effect_state;
    ObjectPosition *partner_position;
    EntityRec *object_position;
    MinigameBody *object_motion;
    EntityRec *object_velocity;
    ObjectPosition *partner_velocity;
    ObjectNodeHeader *init_object;
    ObjectNodeHeader *init_object_base;
    ObjectPosition *partner_xy;
    EntityRec *object_xy;
    ObjectNodeHeader *fall_object;
    unsigned long init_slot_address;
    unsigned long zone_cursor;
    MinigameSlot *object_slot;
    MinigameSlot *position_slot;
    MinigameSlot *motion_slot;
    MinigameBody *base_object;
    ObjectPosition *init_position;

    state = game->stage;
    base_object = &scene_object_payload_alias;
    switch (state) {
    case 0:
        object_index = 3;
        do {
            game->times[object_index] = 0;
            object_index -= 1;
        } while (object_index >= 0);
        object_index = 2;
        motion_mode = 1;
        game->second_finisher = -1;
        game->first_finisher = -1;
        game->rec[0] = &view_reference_entity;
        game->angle[0] = (s16 *)&base_object->unk_10;
        for (; object_index >= 0; object_index--) {
            init_object = game->node[object_index];
            game->rec[object_index + 1] = init_object->position;
            init_object_base = game->node[object_index];
            object_motion = NODE_BODY(init_object_base);
            object_motion->actor_state = motion_mode;
            object_motion->actor_speed = 0;
            object_motion->zone_index = 0;
            object_motion->cycles = 0;
            game->angle[object_index + 1] = &((EntityRec *)(init_object_base + 1))->facing;
        }
        base_object->player_state = 0;
        object_index = 3;
        init_flags = 0x10000000;
        /* Advance integer cursors so the last decrement cannot form an invalid pointer. */
        zone_cursor = (unsigned long)game + 3 * sizeof(game->runner_zone[0]);
        init_slot_address = (unsigned long)&game->rec[3];
        init_value = 0x04A00000;
loop_3:
            (*((ObjectPosition **)init_slot_address))->x.v = init_flags;
            object_index -= 1;
            (*((ObjectPosition **)init_slot_address))->y.v = init_value;
            init_position = *((ObjectPosition **)init_slot_address);
            init_slot_address -= sizeof(game->rec[0]);
            init_value += 0xFFC00000;
            init_position->velocity_z.v = 0;
            init_position->velocity_y.v = 0;
            init_position->velocity_x.v = 0;
            init_position->z.v = 0;
            *(s16 *)(zone_cursor + ((unsigned long)game->runner_zone - (unsigned long)game)) = 0;
            zone_cursor -= sizeof(game->runner_zone[0]);
        if (object_index >= 0)
            goto loop_3;
        game->stage = (s16) ((u16) game->stage + 1);
                        /* fallthrough */
    case 1:
        start_timer = game->timer - 1;
        game->timer = start_timer;
        if ((start_timer << 0x10) <= 0) {
            base_object->player_state = 1;
            game->timer = 0x20U;
            game->stage = (s16) ((u16) game->stage + 1);
            SD_Call(0x521);
        }
        break;
    case 2:
        if ((s16) game->timer == 0x10) {
            SD_Call(0x700);
            SD_Call(0x702);
            object_index = 2;
            phase_value = 3;
            do {
                fall_object = game->node[object_index];
                object_index -= 1;
                ((MinigameBody *)(fall_object + 1))->actor_state = phase_value;
            } while (object_index >= 0);
        }
        if ((s16) game->timer < 0x10) {
            object_index = 3;
            partner_index = 0xFFF00000;
            do {
                fall_position = game->rec[object_index];
                timer_bits = (s16)game->timer;
                pair_value = fall_position->x.v;
                timer_bits <<= 0x10;
                pair_value += partner_index;
                pair_value += timer_bits;
                fall_position->x.v = pair_value;
                fall_random = rand(fall_position);
                if (fall_random == ((fall_random / 3) * 3)) {
                    spawn_person_radial_effects(game->rec[object_index]);
                }
                object_index -= 1;
            } while (object_index >= 0);
        }
        fall_timer = game->timer - 1;
        game->timer = fall_timer;
        if ((fall_timer << 0x10) <= 0) {
            s32 stage;

            base_object->player_state = 2;
            stage = game->stage;
                                     /* MATCH: the state load precedes timer materialization. */
            transition_timer = 0x10;
            game->timer = transition_timer;
            game->stage = (s16) (stage + 1);
        }
        break;
    case 3:
        object_index = 3;
        do {
            drop_position = game->rec[object_index];
            drop_position->x.v += 0xFFF00000;
            drop_random = rand();
            if (drop_random == ((drop_random / 3) * 3)) {
                spawn_person_radial_effects(game->rec[object_index]);
            }
            object_index -= 1;
        } while (object_index >= 0);
        drop_timer = game->timer - 1;
        game->timer = drop_timer;
        if ((drop_timer << 0x10) <= 0) {
            s32 stage;

            base_object->player_state = 3;
            object_index = 2;
            shuffle_value = 0x100;
            shuffle_object = (ObjectNodeHeader *)0xC0000;
            do {
                object_motion = NODE_BODY(game->node[object_index]);
                object_motion->path_index = object_index;
                object_index -= 1;
                object_motion->actor_state = shuffle_value;
                object_motion->waypoint_index = 0;
                object_motion->actor_speed = (s32) shuffle_object;
            } while (object_index >= 0);
            object_index = 0xA;
            do {
                object_index -= 1;
                partner_index = rand() % 3;
                bounce_x = rand() % 3;
                shuffle_value = ((MinigameBody *)(game->node[partner_index] + 1))->path_index;
                ((MinigameBody *)(game->node[partner_index] + 1))->path_index = ((MinigameBody *)(game->node[bounce_x] + 1))->path_index;
                ((MinigameBody *)(game->node[bounce_x] + 1))->path_index = shuffle_value;
            } while (object_index >= 0);
            SD_Call(0x1702);
            stage = game->stage;
            game->stage = (s16) (stage + 1);
        }
        break;
    case 4:
        game->timer = (u16) (game->timer + 1);
        if (game->second_finisher >= 0) {
            s32 stage;

            if (game->first_finisher != 0) {
                clear_resident_bit(0x58F);
            } else {
                set_resident_bit(0x58F);
            }
            object_index = game->first_finisher;
            if (game->second_finisher < object_index) {
                game->first_finisher = (s16) (u16) game->second_finisher;
                game->second_finisher = object_index;
            }
            one = 1;
            collision_value = game->first_finisher;
            pair_value = game->second_finisher;
            winning_mask = keima_selection_mask;
            collision_value = one << collision_value;
            pair_value = one << pair_value;
            object_index = collision_value + pair_value;
            if (winning_mask != object_index) {
                keima_payout_remaining = 0;
            }
            game->timer = 0x40U;
            game->result_scale = 0x400U;
            game->result_angle_z = 0U;
            dialog_args.x = 0x28;
            dialog_args.y = 0x58;
            dialog_args.width = 0xF0;
            dialog_args.height = 0x50;
            dialog_args.tpage_mode = 2;
            dialog_args.flags = one;
            dialog_args.color = 0;
            dialog_args.state = 0;
            dialog_args.delay = 8;
            dialog_args.owner = game;
            func_80021120(&D_80022514, &dialog_args);
            stage = game->stage;
            game->stage = (s16) (stage + 1);
        }
        break;
    case 5:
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
                                     /* MATCH: the state load precedes timer materialization. */
            game->timer = 0x10;
            game->stage = (s16) (stage + 1);
        }
        break;
    case 6:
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
                                     /* MATCH: the state load precedes timer materialization. */
            transition_timer = 0x21;
            game->timer = transition_timer;
            game->stage = (s16) (stage + 1);
        }
        break;
    case 7:
        game->result_angle_z = (u16) (game->result_angle_z + 0xA0);
        settle_timer = game->timer - 1;
        game->timer = settle_timer;
        settle_timer_signed = settle_timer << 0x10;
        game->result_scale = (u16) (game->result_scale + ((s32) (0x1EDC
            - (s16) game->result_scale) >> 1));
        if (settle_timer_signed <= 0) {
            s32 stage;

            game->result_angle_z = 0U;
            stage = game->stage;
            transition_timer = 0x10;
            game->timer = transition_timer;
            game->stage = (s16) (stage + 1);
        }
        break;
    case 8:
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
                gold_total = town_money;
                gold_remaining = keima_payout_remaining;
                payout_handle = race_track_payout_widget;
                gold_total += gold_remaining;
                town_money = gold_total;
                set_advance_inner_value_callback(payout_handle);
            }
            stage = game->stage;
                                     /* MATCH: the state load precedes timer materialization. */
            transition_timer = 0x8F;
            game->timer = transition_timer;
            game->stage = (s16) (stage + 1);
        }
        break;
    case 9:
        if ((s16) game->timer == 0x64) {
            SD_Call(0x702);
        }
        result_timer = game->timer - 1;
        game->timer = result_timer;
        if ((result_timer << 0x10) <= 0) {
            SD_Call(0x72);
            game->timer = 0x1EU;
            game->flags = (u16) (game->flags | 0x8000);
            game->stage = (u16) (game->stage + 1);
        }
        break;
    case 10:
        exit_timer = game->timer - 1;
        game->timer = exit_timer;
        if ((exit_timer << 0x10) <= 0) {
            s32 stage;

            base_object->player_state = 4;
            stage = game->stage;
            game->stage = (s16) (stage + 1);
        }
        break;
    }
    if ((u32) ((u16) game->stage - 6) < 3U) {
        payout_amount = keima_payout_remaining;
        if (payout_amount >= 0x3E8) {
            payout_gold = &town_money;
            payout_carry = *payout_gold;
            payout_amount -= 0x3E8;
            keima_payout_remaining = payout_amount;
            payout_carry += 0x3E8;
            *payout_gold = payout_carry;
        } else if (payout_amount >= 0x64) {
            payout_gold = &town_money;
            payout_carry = *payout_gold;
            payout_amount -= 0x64;
            keima_payout_remaining = payout_amount;
            payout_carry += 0x64;
            *payout_gold = payout_carry;
        }
    }
    effect_state = (u16) game->stage;
    if ((u32) (effect_state - 5) < 5U) {
        object_index = (s16) effect_state < 9;
        func_80023E6C(0x50, game->first_finisher, game, object_index);
        func_80023E6C(-0xF0, game->second_finisher, game, object_index);
        func_80023E6C(0xA0, 4, game, object_index);
        func_80023E6C(-0xA0, 4, game, object_index);
    }
    object_index = 0;
    if ((s16)game->stage >= 4) {
        object_slot = (MinigameSlot *)game;
object_pairs:
        partner_index = object_index + 1;
        if (partner_index < 4) {
            position_slot = object_slot;
            motion_slot = object_slot;
            do {
                object_position = position_slot->rec;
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
                        pair_value = object_position->unk_0C;
                        collision_value = object_position->unk_10;
                        pair_value = abs(pair_value);
                        collision_value = abs(collision_value);
                        pair_value += collision_value;
                        if (pair_value <= 0x3FFFF) {
                            x_step = rcos(*position_slot->angle);
                            position_slot->rec->unk_0C = (s32) (x_step << 6);
                            other_x = rsin(*position_slot->angle);
                            position_slot->rec->unk_10 = (s32) (other_x << 6);
                        }
                        object_velocity = position_slot->rec;
                        partner_xy = game->rec[partner_index];
                        x_or_distance = object_velocity->x.w.i;
                        x_step = ((s16 *) &object_velocity->unk_10)[1];
                        other_x = partner_xy->x.w.i;
                        pair_value = object_velocity->y.w.i;
                        y_step = ((s16 *) &object_velocity->unk_0C)[1];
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
                            x_or_distance = -object_velocity->unk_0C;
                            bounce_x = object_velocity->unk_10;
                        } else {
                            x_or_distance = object_velocity->unk_0C;
                            bounce_x = -object_velocity->unk_10;
                        }
                        collision_value = 0x30000;
                        if (object_index != 0) {
                            object_motion = NODE_BODY(motion_slot->node);
                            object_motion->actor_impulse_x = (s32) (object_motion->actor_impulse_x + bounce_x);
                            object_motion->unk_10 = (s32) (object_motion->unk_10 + x_or_distance);
                            collision_value |= 0xFFFF;
                            other_speed_y = game->rec[partner_index]->velocity_x.v;
                            pair_value = game->rec[partner_index]->velocity_y.v;
                            other_speed_y = abs(other_speed_y);
                            pair_value = abs(pair_value);
                            collision_value = collision_value < (other_speed_y + pair_value);
                            if (!collision_value) {
                                x_step = rcos(*game->angle[partner_index],
                                    (void *) x_or_distance, y_step, other_y);
                                game->rec[partner_index]->velocity_x.v = (x_step << 6);
                                other_x = rsin(*game->angle[partner_index]);
                                game->rec[partner_index]->velocity_y.v = (other_x << 6);
                            }
                            partner_velocity = game->rec[partner_index];
                            object_xy = motion_slot->rec;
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
                            if (partner_index != 0) {
                                goto object_collision;
                            }
                        }
                        base_object->player_impulse_x = (s32) (base_object->player_impulse_x + bounce_x);
                        base_object->player_impulse_y = (s32) (base_object->player_impulse_y + x_or_distance);
                        break;
object_collision:
                        object_motion = (MinigameBody *)(game->node[partner_index - 1] + 1);
                        object_motion->actor_impulse_x = (s32) (object_motion->actor_impulse_x + bounce_x);
                        object_motion->unk_10 = (s32) (object_motion->unk_10 + x_or_distance);
                    }
                }
                partner_index += 1;
            } while (partner_index < 4);
        }
        object_index += 1;
        object_slot = (MinigameSlot *) ((u8 *) object_slot + 4);   /* one pointer slot */
        if (object_index >= 3) {
            other_x = resolve_actor_zone_collisions(game->rec[0], &game->runner_zone[0], &base_object->player_impulse_x, &base_object->player_impulse_y);
            if (other_x != 0) {
                base_object->player_speed = 0;
            }
            object_index = 1;
            do {
                moving_object = game->node[object_index - 1];
                object_motion = NODE_BODY(moving_object);
                x_step = resolve_actor_zone_collisions(game->rec[object_index], &game->runner_zone[object_index],
                    &object_motion->actor_impulse_x, &object_motion->unk_10);
                if (x_step != 0) {
                    object_motion->actor_speed = 0;
                }
                object_index += 1;
            } while (object_index < 4);
        } else {
            goto object_pairs;
        }
    } else {
        return;
    }
}
