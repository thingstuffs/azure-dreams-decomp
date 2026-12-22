#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/animation.h"
#include "town/scene/collection.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#define AZ_FOREIGN_LOCAL_FUNC_802441A4
#include "town/devkit/old_minigame_imports.h"
#undef AZ_FOREIGN_LOCAL_FUNC_802441A4


void func_802441A4();                    /* Unprototyped: this site's argument count or types differ from the foreign program's import prototype */
#include "town/scene/value_total_data.h"
extern u8 D_80095AA0[16];
/* Updates the betting game, its animations, and payout or refund coins. */
void update_betting_game(BettingGame *game) {
    BettingCoinSpawnData spawn_data;
    s16 hundreds;
    s16 tens;
    s16 ones;
    s32 next_kind;
    s16 random_kind;
    s16 coins_left;
    s32 next_coin;
    s32 state_or_buttons;
    void **sprite_entry;
    s32 column_offset;
    s32 round_handle;
    s32 odds;
    s32 coin_angle;
    s32 sprite_scale;
    s32 coin_count;
    s32 sprite_index;
    s32 payout_or_index;
    u16 rotation;
    u16 initial_flags;
    s32 payout_steps;
    u16 payout_delay;
    u16 finish_delay;
    u16 refund_steps;
    s16 repeat_delay;
    u16 spin_delay;
    u16 move_delay;
    u16 result_delay;
    s32 flags_or_z;
    s32 state_or_x;
    DevkitMinigameWork *input;
    TownRoundAnimation *animated_sprite;
    SpriteFrameState *sprite_data;
    CollectionCenterControlBody *game_data;
    ObjectNodeHeader *sprite;
    BettingScoreSprite *score_sprite;

    input = &D_8012F130;
    animated_sprite = &collection_round_work;
    state_or_buttons = game->state;
    game_data = NODE_BODY(game->center);
    switch (game->state) {
    case 0:
        initial_flags = game->flags;
        D_802BC5C8[0] = 1;
        game->selection = 3;
        game->bet_units = 0;
        game->bet = 0;
        game->flags = initial_flags & 0xFFFD;
        func_802441A4(input);
        func_80058F88(0x700);
        flags_or_z = game->flags;
        state_or_x = 1;
        game->state = state_or_x;
        game->flags = flags_or_z & 0xFFF7;
        spawn_data.body.state = 0;
        spawn_data.body.entity = game;
        spawn_data.body.kind = 2;
        do {
            spawn_data.body.threshold = 9;
            do {
                spawn_data.position.y.v = 0x03E00000;
                spawn_data.position.velocity_x.v = spawn_data.position.velocity_y.v
                    = spawn_data.position.velocity_z.v = 0;
                column_offset = spawn_data.body.kind << 0x16;
                state_or_x = 0x05200000 - column_offset;
                spawn_data.position.x.v = state_or_x;
                flags_or_z = 0 - (spawn_data.body.threshold << 0x13);
                spawn_data.position.z.v = flags_or_z;
                func_80529438(&spawn_data.body, &spawn_data.position, column_offset);
                next_coin = --spawn_data.body.threshold;
            } while ((s16)next_coin >= 0);
            next_kind = --spawn_data.body.kind;
        } while ((s16)next_kind >= 0);
        sprite_index = 2;
        sprite_scale = 0x1000;
        sprite_entry = betting_game_score_sprite_sources_end;
        do {
            sprite = func_800374FC(0x112, &scene_object_factory_data);
            if (sprite != NULL) {
                sprite_data = sprite->sprite;
                sprite->update_callback = D_8052B054;
                func_8003BC18(sprite, &score_sprite_draw_callback_address);
                sprite->position->x.v = (sprite_index << 0x17) + 0x04600000;
                sprite->position->y.v = 0x03600000;
                sprite->position->z.v = -0x2000000;
                sprite_data->scale_y = sprite_scale;
                sprite_data->scale_x = sprite_scale;
                sprite_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite_data->source = *sprite_entry;
                sprite_data->frame_index = 0;
                sprite_data->frame_ticks = 0;
                sprite_data->color.word = 0x808080;
                score_sprite = NODE_BODY(sprite);
                score_sprite->game = game;
            }
            sprite_index--;
            sprite_entry--;
        } while (sprite_index >= 0);
        break;
    case 1:
        if (game->selection != 3) {
            round_handle = func_80232868(0, -0x50, 0x40);
            odds = 6 /(game->selection + 1);
            betting_round_handle[0] = round_handle;
            game->odds = odds;
            if (func_80052374(odds) == 0) {
                town_motion_state.velocity_x.v = town_motion_state.velocity_y.v = town_motion_state.velocity_z.v = 0;
                animated_sprite->angle = 0;
                func_802445FC((s32)betting_sprite_animation);
                animated_sprite->animation = (s32)betting_fall_sprite_animation;
                animated_sprite->update = D_8052B1EC;
            }
            game_data->phase = 1;
            game_data->phase_value = 0x10;
            game_data->stop_ticks = 0x14;
            game->timer = 5;
            game->state = 2;
        }
        break;
    case 2:
        if (input->buttons & 0x5000) {
            repeat_delay = game->timer--;
            if (repeat_delay < 0) {
                game->timer = 0;
            }
        } else {
            game->timer = 5;
        }
        if (((input->pressed_buttons & 0x1000) || ((input->buttons & 0x1000) && ((s16)game->timer <= 0)))
            && (game->bet <= 0x1869F) && (scene_value_total >= 0x3E8)) {
            scene_value_total_base_alias[1] = scene_value_total - 0x3E8;
            game->bet += 1000;
        } else if (((input->pressed_buttons & 0x4000) || ((input->buttons & 0x4000) && ((s16)game->timer <= 0)))
            && (game->bet >= 0x3E8)) {
            scene_value_total_base_alias[1] = scene_value_total + 0x3E8;
            game->bet -= 1000;
        }
        game->bet_units = game->bet / 1000;
        state_or_buttons = input->pressed_buttons;
        if (state_or_buttons & 0x20) {
            if (game->bet > 0) {
                game->state = 3;
                game->timer = 9;
                town_motion_state.velocity_z.v = -0x240000;
            }
        } else if (input->pressed_buttons & 0x40) {
            if (game_data->phase != 0) {
                game_data->phase = 3;
            }
            game->state = 0xA;
            func_80244660(animated_sprite, &town_motion_state.x.v, &D_80095AA0);
        }
        break;
    case 3:
        animated_sprite->angle = (animated_sprite->angle + 0x200) & 0xFFF;
        spin_delay = --game->timer;
        if ((spin_delay << 0x10) <= 0) {
            game->timer = 0xA;
            town_motion_state.velocity_x.v = (0x03600000 - town_motion_state.x.v) / game->timer;
            town_motion_state.velocity_y.v = (0x02A00000 - town_motion_state.y.v) / (s16)game->timer;
            game->state = 0xB;
        }
        break;
    case 11:
        animated_sprite->angle = (animated_sprite->angle + 0x200) & 0xFFF;
        move_delay = --game->timer;
        if ((move_delay << 0x10) <= 0) {
            town_motion_state.x.v = 0x03600000;
            town_motion_state.y.v = 0x02A00000;
            town_motion_state.velocity_z.v = 0x180000;
            town_motion_state.velocity_x.v = town_motion_state.velocity_y.v = 0;
            game->state = 0xC;
        }
        break;
    case 12:
    {
        s32 landing_z;
        s32 *position_z;
        position_z = &town_motion_state.z.v;
        landing_z = -0x1000000;
        rotation = (animated_sprite->angle + 0x200) & 0xFFF;
        animated_sprite->angle = rotation;
        if ((*position_z >= landing_z) && (rotation == 0)) {
            *position_z = landing_z;
            game->state = 4;
            func_80244660(animated_sprite, &town_motion_state.x.v, &D_80095AA0);
            func_80244588();
        }
        break;
    }
    case 4:
        if ((input->pressed_buttons & 0x20) && (game_data->phase == 2)) {
            func_802445FC((s32)betting_launch_sprite_animation);
            town_motion_state.velocity_y.v = 0x48000;
            town_motion_state.velocity_z.v = -0xC0000;
            game->frame = 0;
            game->state = 5;
        }
        break;
    case 5:
        town_motion_state.y.v += town_motion_state.velocity_y.v;
        town_motion_state.z.v += town_motion_state.velocity_z.v;
        if (town_motion_state.velocity_z.v <= 0x9FFFF) {
            town_motion_state.velocity_z.v += 0x20000;
        }
        switch ((s16)game->frame++) {
        case 0x0:
            func_802445FC((s32)betting_bounce_sprite_animation_a);
            break;
        case 0x5:
            func_802445FC((s32)betting_bounce_sprite_animation_b);
            break;
        case 0x14:
            town_motion_state.velocity_z.v = -0xC0000;
            town_motion_state.velocity_y.v = 0x18000;
            func_802445FC((s32)betting_sprite_animation);
            break;
        case 0x19:
        case 0x29:
        case 0x35:
            func_802445FC((s32)&betting_bounce_sprite_animation_a[0x10]);
            break;
        case 0x15:
        case 0x25:
        case 0x31:
        case 0x3E:
            func_802445FC((s32)&betting_launch_sprite_animation[8]);
            break;
        case 0x24:
            town_motion_state.velocity_z.v = -0x80000;
            town_motion_state.velocity_y.v = 0x20000;
            func_802445FC((s32)betting_sprite_animation);
            break;
        case 0x30:
            town_motion_state.velocity_z.v = -0x40000;
            func_802445FC((s32)betting_sprite_animation);
            break;
        case 0x3D:
            town_motion_state.velocity_z.v = -0x38000;
            func_802445FC((s32)betting_sprite_animation);
            break;
        }
        if (game_data->phase == 3) {
            town_motion_state.velocity_z.v = -0x50000;
            town_motion_state.velocity_y.v = 0;
            town_motion_state.z.v = -0x400000;
            func_802445FC((s32)betting_sprite_animation);
            game->frame = 0;
            game->state = 6;
        }
        break;
    case 6:
        town_motion_state.z.v += town_motion_state.velocity_z.v;
        town_motion_state.velocity_z.v += 0x10000;
        switch ((s16)game->frame++) {
        case 0:
        case 11:
        case 19:
            func_802445FC((s32)betting_bounce_sprite_animation_a);
            break;
        case 5:
            func_802445FC((s32)betting_bounce_sprite_animation_b);
            break;
        case 10:
            town_motion_state.velocity_z.v = -0x40000;
            func_802445FC((s32)betting_sprite_animation);
            break;
        case 18:
            town_motion_state.velocity_z.v = -0x30000;
        /* fallthrough */
        case 26:
            func_802445FC((s32)betting_sprite_animation);
            break;
        }
        if ((s16)game->frame == 0x1C) {
            game_data->phase = 4;
            town_motion_state.velocity_z.v = 0;
            town_motion_state.z.v = -0x400000;
            func_802445FC((s32)betting_sprite_animation);
            game->frame = 3;
            game->state = 7;
        }
        break;
    case 7:
        town_motion_state.x.v = (func_8006A3A4(0x1000 - (s16)game->timer) * 0xA00) + 0x03600000;
        town_motion_state.y.v = (func_8006A470(0x1000 - (s16)game->timer) * 0xA00) + 0x03600000;
        result_delay = --game->frame;
        if ((result_delay << 0x10) == 0) {
            func_802445FC((s32)betting_result_sprite_animation);
        }
        if (game_data->phase == 0) {
            func_802441A4();
            if (game->selection == game->result) {
                game_data->phase = 6;
                game->timer = 0x1E;
                game->state = 8;
            } else {
                game->bet = 0;
                game->state = 0xA;
            }
        }
        break;
    case 8:
    {
        payout_steps = game->bet_units - 2;
        game->bet_units = payout_steps;
        if ((s16)payout_steps < 0) {
            game->bet_units = 0;
            game->flags |= 8;
        }
        payout_delay = --game->timer;
        if (((payout_delay << 0x10) <= 0) && (game->flags & 8)) {
            game->timer = 0xF0;
            payout_or_index = game->bet * game->odds / 1000;
            ones = payout_or_index % 10;
            tens = (payout_or_index / 10) % 10;
            spawn_data.remaining[0] = ones;
            spawn_data.remaining[1] = tens;
            hundreds = ((payout_or_index / 10) / 10) % 10;
            coin_count = ones;
            coin_count += tens;
            coin_count += hundreds;
            spawn_data.remaining[2] = hundreds;
            if (coin_count < 0xA) {
                if (hundreds > 0) {
                    coin_count += 9;
                    spawn_data.remaining[2] = hundreds - 1;
                    spawn_data.remaining[1] = tens + 0xA;
                } else if (tens > 0) {
                    coin_count += 9;
                    spawn_data.remaining[1] = tens - 1;
                    spawn_data.remaining[0] = ones + 0xA;
                }
            }
            payout_or_index = 0;
            game->flags &= 0xFFF7;
            spawn_data.body.state = 1;
            spawn_data.body.entity = game;
            spawn_data.body.scene_active = 0;
            spawn_data.body.timer = 8;
            if (coin_count > 0) {
                do {
                    do {
                        random_kind = func_80071494() % 3;
                        spawn_data.body.kind = random_kind;
                        coins_left = spawn_data.remaining[random_kind];
                    } while (coins_left <= 0);
                    /* BYTES: Removing the one-trip loop reschedules the count update. */
                    do {
                        spawn_data.remaining[random_kind] = coins_left - 1;
                    } while (0);
                    spawn_data.position.x.v = 0x03600000;
                    coin_angle = (payout_or_index << 0xC) / coin_count;
                    payout_or_index++;
                    spawn_data.position.y.v = 0x03600000;
                    spawn_data.position.z.v = -0x800000;
                    spawn_data.position.velocity_x.v = func_8006A3A4(coin_angle) * 0x140;
                    spawn_data.position.velocity_y.v = func_8006A470(coin_angle) * 0x140;
                    spawn_data.position.velocity_z.v = -0x80000;
                    func_80529438(&spawn_data.body, &spawn_data.position);
                } while (payout_or_index < coin_count);
            }
            game->state = 9;
        }
        break;
    }
    case 9:
        finish_delay = --game->timer;
        if ((finish_delay << 0x10) <= 0) {
            func_80232A08(betting_round_handle[0]);
            game->state = 0;
            game->flags |= 2;
        }
        break;
    case 10:
        if (game->bet != 0) {
            u32 *score = &scene_value_total;
            scene_value_total_base_alias[1] = *score + (((s16)game->bet_units >= 2) ? 0x7D0 : 1000);
        }
        refund_steps = game->bet_units - 2;
        game->bet_units = refund_steps;
        if ((refund_steps << 0x10) <= 0) {
            func_80232A08(betting_round_handle[0]);
            game->bet_units = 0;
            game->state = 0;
            game->flags |= 0xA;
        }
        break;
    }
    game->flags &= 0xFFFE;
}
