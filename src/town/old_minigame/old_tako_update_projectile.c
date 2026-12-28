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
#include "shared/object_flags.h"


/* A projectile of the older tako game: runs its modes, counts a hit and updates its sprite. */
void old_tako_update_projectile(RisingEffectObject *obj, ObjectPosition *state_held, SpriteFrameState *incoming) {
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

    root = obj->thrower;
    root->flags |= TAKO_TARGET_SHOT_ALIVE;
    root_obj = root->parent;

    if (root->deflect_count == 9) {
        if (obj->mode == TAKO_SHOT_FLIGHT && state_held->x.v <= 0x04DFFFFF) {
            switch (root->column) {
            case 0:
                incoming->color.c.r = 0xFF;
                for (count = 3; count >= 0; count--) {
                    old_tako_create_trail_particle(state_held);
                }
                break;
            case 1:
                incoming->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                for (count = 2; count >= 0; count--) {
                    old_tako_create_brief_particle(state_held);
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
    case TAKO_SHOT_WIND_UP:
        if (obj->timer == 0x10) {
            root->flags |= TAKO_TARGET_THROWING;
        } else {
            root->flags &= 0xFFFF & ~TAKO_TARGET_THROWING;
        }
        obj->timer--;
        if (obj->timer > 0) {
            break;
        }
        SD_Call_80058F88(0x518);
        root->parent->shots_launched++;
        obj->mode = TAKO_SHOT_FLIGHT;
        incoming->flags &= ~SPRITE_HIDDEN;
        break;

    case TAKO_SHOT_FLIGHT:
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
            obj->mode = TAKO_SHOT_BURST;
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
        if (obj->flags & TAKO_SHOT_ANSWERED) {
            break;
        }

        kind = root_obj->press_ticks - 3;
        if (kind < 3U) {
            SD_Call_80058F88(0x513);
            obj->velocity_x = 0x180000;
            obj->mode = TAKO_SHOT_DEFLECTED;
            obj->flags |= TAKO_SHOT_ANSWERED;
            data1 = root->parent;
            root->deflect_count++;
            data1->score += 2;
            if (root->deflect_count == 10) {
                data1 = root->parent;
                data1->score += 10;
            }
            break;
        }
        if (kind >= 7U) {
            break;
        }

        SD_Call_80058F88(0x510);
        obj->flags |= TAKO_SHOT_ANSWERED;
        spawn_data = root->parent;
        count = 1;
        spawn_data->score++;
        scale = ONE;
        do {
            child = allocate_flagged_object_node_800373DC(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
            if (child != NULL) {
                child->update_callback = old_tako_drift_and_shrink_effect;
                register_node_8003BC18(child, project_sprite_chain_8003C558);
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
                    position->velocity_y.v = WORLD_UNITS(8);
                } else {
                    child_sprite->source = rising_effect_split_negative_velocity_y_sprite_source;
                    position->velocity_y.v = WORLD_UNITS(-8);
                }
                child_sprite->frame_index = 0;
                child_sprite->frame_ticks = 0;
                child_sprite->color.word = COLOR_NEUTRAL;
            }
            count--;
        } while (count >= 0);
        obj->mode = TAKO_SHOT_REMOVE;
        break;

    case TAKO_SHOT_BURST:
        for (count = 7; count >= 0; count--) {
            x = (((rand_80071494() & 0xFF) - 0x80) << 14) + state_held->x.v;
            rnd = rand_80071494();
            old_tako_create_tinted_particle(0, x, state_held->y.v + 0x80000,
                          ((rnd % 80) << 16) + 0xFFB00000);
        }
        obj->timer--;
        if (obj->timer <= 0) {
            obj->mode = TAKO_SHOT_REMOVE;
        }
        break;

    case TAKO_SHOT_DEFLECTED:
        root->flags |= TAKO_TARGET_DARKEN;
        sum3 = state_held->x.v + obj->velocity_x;
        state_held->x.v = sum3;
        if (sum3 > 0x055FFFFF) {
            obj->timer = 5;
            SD_Call_80058F88(0x50C);
            obj->mode = TAKO_SHOT_DEFLECTED_BURST;
        }
        break;

    case TAKO_SHOT_DEFLECTED_BURST:
        root->flags |= TAKO_TARGET_DARKEN;
        for (count = 7; count >= 0; count--) {
            x4 = (((rand_80071494() & 0xFF) - 0x80) << 14) + 0x05600000;
            color = ((rand_80071494() & 0x3F) << 16) | 0xFFC00000;
            old_tako_create_tinted_particle(0, x4, state_held->y.v + 0x80000, color);
        }

        obj->timer--;
        if (obj->timer <= 0) {
            obj->mode = TAKO_SHOT_REMOVE;
        }
        break;

    case TAKO_SHOT_REMOVE:
        root->flags &= 0xFFFF & ~TAKO_TARGET_SHOT_ALIVE;
        {
            u16 *flags = &NODE_HEADER(obj)->flags;
            *flags |= NODE_REMOVE;
        }
        scene_object_flags |= OBJECT_REMOVE_PENDING;
        break;

    default:
        break;
    }
}
