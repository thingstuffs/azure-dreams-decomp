#include "common.h"
#include "town/scene/collection.h"
#include "shared/entity.h"
#include "shared/minigame_body.h"
#include "shared/vector.h"
#include "town/scene/effect.h"
#include "sdk/libc.h"
#include "town/scene/animation.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "town/scene/object.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node_flags.h"


/* Per-frame step for the town scene object: dispatch its mode and update the sprite it draws. */
void animate_rising_effect_object(RisingEffectObject *obj, ObjectPosition *state_held, SpriteFrameState *incoming) {
    ObjectNodeHeader *child;
    RisingScoreChild *payload;
    s16 timer;
    s32 step;
    s32 new_x;
    s32 sum3;
    s32 count;
    s32 x;
    s32 rnd;
    s32 x4;
    s32 color;
    s32 work_value;
    s16 scale;
    u16 kind;
    RisingScorePanel *root;
    TownScoreCounterBody *root_obj;
    ObjectPosition *position;
    TownScoreCounterBody *data1;
    TownScoreCounterBody *spawn_data;
    SpriteFrameState *child_sprite;
    SpriteColor *money;
    s32 delta;

    root = obj->root;
    root->flags |= 1;
    root_obj = root->score;

    if (root->progress == 9) {
        if (obj->mode == 1 && state_held->x.v <= 0x04DFFFFF) {
            switch (root->column) {
            case 0:
                incoming->color.c.r = 0xFF;
                for (count = 3; count >= 0; count--) {
                    spawn_offset_seed_effect(state_held);
                }
                break;
            case 1:
                incoming->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                for (count = 2; count >= 0; count--) {
                    spawn_scattered_seed_effect(state_held);
                }
                break;
            case 2:
                timer = incoming->scale_y + 0x200;
                incoming->scale_x = incoming->scale_y = timer;
                break;
            }
        }
    }

    switch (obj->mode) {
    case 0:
        if (obj->timer == 0x10) {
            root->flags |= 4;
        } else {
            root->flags &= 0xFFFB;
        }
        obj->timer--;
        if (obj->timer > 0) {
            break;
        }
        SD_Call_80058F88(0x518);
        root->score->completed++;
        obj->mode = 1;
        incoming->flags &= ~SPRITE_HIDDEN;
        break;

    case 1:
        step = obj->velocity_x + obj->accel_x;
        obj->velocity_x = step;
        new_x = state_held->x.v + obj->velocity_x;
        state_held->x.v = new_x;
        if (new_x <= 0x0427FFFF) {
            obj->timer = 6;
            money = &devkit_reference_tile_object.color;
            if (money->c.r >= 9U) {
                money->word += 0xFFF7F7F8;
            }
            incoming->flags |= SPRITE_HIDDEN;
            SD_Call_80058F88(0x506);
            obj->mode = 2;
            break;
        }

        delta = town_motion_state.y.v - state_held->y.v;
        delta = abs(delta);
        if (delta > 0x200000) {
            break;
        }
        if (new_x > 0x043FFFFF) {
            break;
        }
        if (obj->flags & 4) {
            break;
        }

        kind = root_obj->counter - 3;
        if (kind < 3U) {
            SD_Call_80058F88(0x513);
            obj->velocity_x = 0x180000;
            obj->mode = 3;
            obj->flags |= 4;
            data1 = root->score;
            root->progress++;
            data1->score += 2;
            if (root->progress == 10) {
                data1 = root->score;
                data1->score += 10;
            }
            break;
        }
        if (kind >= 7U) {
            break;
        }

        SD_Call_80058F88(0x510);
        obj->flags |= 4;
        spawn_data = root->score;
        count = 1;
        spawn_data->score++;
        scale = ONE;
        do {
            child = allocate_flagged_object_node_800373DC(0x136);
            if (child != NULL) {
                child->update_callback = advance_effect_and_reduce_scale;
                register_node_8003BC18(child, score_sprite_draw_callback_address);
                position = child->position;
                child_sprite = child->sprite;
                position->x.v = state_held->x.v;
                position->y.v = state_held->y.v;
                position->z.v = state_held->z.v;
                work_value = obj->velocity_x;
                payload = NODE_BODY(child);
                payload->panel = root;
                payload->step_x = work_value;
                child_sprite->scale_x = child_sprite->scale_y = scale;
                if (count != 0) {
                    child_sprite->source = rising_effect_split_positive_velocity_y_sprite_source;
                    position->velocity_y.v = 0x80000;
                } else {
                    child_sprite->source = rising_effect_split_negative_velocity_y_sprite_source;
                    position->velocity_y.v = -0x80000;
                }
                child_sprite->frame_index = 0;
                child_sprite->frame_ticks = 0;
                child_sprite->color.word = COLOR_NEUTRAL;
            }
            count--;
        } while (count >= 0);
        obj->mode = 0xFF;
        break;

    case 2:
        for (count = 7; count >= 0; count--) {
            x = (((rand_80071494() & 0xFF) - 0x80) << 14) + state_held->x.v;
            rnd = rand_80071494();
            create_colored_object_at_position(0, x, state_held->y.v + 0x80000,
                          ((rnd % 80) << 16) + 0xFFB00000);
        }
        obj->timer--;
        if (obj->timer <= 0) {
            obj->mode = 0xFF;
        }
        break;

    case 3:
        root->flags |= 2;
        sum3 = state_held->x.v + obj->velocity_x;
        state_held->x.v = sum3;
        if (sum3 > 0x055FFFFF) {
            obj->timer = 5;
            SD_Call_80058F88(0x50C);
            obj->mode = 4;
        }
        break;

    case 4:
        root->flags |= 2;
        for (count = 7; count >= 0; count--) {
            x4 = (((rand_80071494() & 0xFF) - 0x80) << 14) + 0x05600000;
            color = ((rand_80071494() & 0x3F) << 16) | 0xFFC00000;
            create_colored_object_at_position(0, x4, state_held->y.v + 0x80000, color);
        }

        obj->timer--;
        if (obj->timer <= 0) {
            obj->mode = 0xFF;
        }
        break;

    case 0xFF:
        root->flags &= 0xFFFE;
        {
            u16 *flags = &NODE_HEADER(obj)->flags;
            *flags |= NODE_REMOVE;
        }
        scene_object_flags |= 0x8000;
        break;

    default:
        break;
    }
}
