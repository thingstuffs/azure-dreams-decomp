#include "common.h"
#include "town/scene/collection.h"
#define U16_AT(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define S16_AT(p, o) (*(s16 *)((u8 *)(p) + (o)))
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_links.h"
#include "town/paired_indicators.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"

/* Work passed with the node's motion and sprite parts. The callback integrates
 * and bounces the position, then awards the value selected by kind. */
typedef struct FallingTownWork {
    IndicatorOwner *owner;
    u16 state;
    u16 timer;
    u8 motion_node[0x15];
    s8 unk_1D;
    u8 pad_1E[0x36];
    s16 kind;
} FallingTownWork;


typedef struct {
    s32 v[3];
} Copy12;


#include "town/scene/value_total_data.h"
extern u8 score_bounce_motion_data[16];
extern Copy12 falling_object_kind_values;
extern u8 falling_object_update_address[16];

/* Per-frame step for the falling town object: integrate its motion and bounce it when it reaches the ground. */
void step_falling_town_object(FallingTownWork *obj, ObjectPosition *motion, SpriteFrameState *part) {
    Copy12 values;
    s32 *valuep;
    s32 object_value;
    s16 state;
    s32 timer1;
    s32 timer3;
    s32 timer4;
    s32 call_result;

    values = falling_object_kind_values;
    valuep = values.v;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;

    obj->owner->blink_flags |= 2;
    state = ((s16)obj->state);

    switch (state) {
    case 0:
        func_8003EA54(part);
        motion->velocity_z.v += 0x40000;
        obj->unk_1D = 0;
        if (motion->z.v < 0) {
            return;
        }
        motion->z.v = 0;
        obj->timer = 15;
        motion->velocity_x.v = ((func_80071494() % 448) - 128) << 12;
        motion->velocity_y.v = ((func_80071494() % 160) + 64) << 12;
        motion->velocity_z.v = -0x100000;
        obj->state++;
        return;
    case 1:
        func_8003EA54(part);
        motion->velocity_z.v += 0x40000;
        timer1 = obj->timer - 1;
        obj->timer = timer1;
        if (motion->z.v < 0) {
            return;
        }
        if ((s16)timer1 > 0) {
            motion->z.v = 0;
            motion->velocity_z.v = -motion->velocity_z.v;
            return;
        }
        motion->z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        motion->velocity_z.v = ((func_80071494() & 0xFF) << 11) + 0xFFEB0000;
        obj->timer = (func_80071494() & 0xF) + 30;
        obj->state++;
        return;
    case 2:
        func_8003EA54(part);
        motion->velocity_z.v += 0x30000;
        obj->timer--;
        if (motion->z.v >= 0) {
            motion->z.v = 0;
            if (((s16)obj->timer) < 0) {
                object_value = falling_object_settled_sprite_sources[obj->kind];
                part->clut = 0;
                part->frame_index = 0;
                part->frame_ticks = 0;
                part->source = object_value;
                motion->velocity_z.v = 0;
                obj->timer = 150;
                obj->state++;
            } else {
                motion->velocity_z.v = -motion->velocity_z.v >> 1;
            }
        }
        call_result = func_80240810(falling_object_update_address, motion, score_bounce_motion_data, &town_motion_state);
        if (call_result != 0) {
            scene_value_total = values.v[obj->kind] * 1000 + scene_value_total;
            /* BYTES: the state is stored through a computed address; a member store is scheduled across the scene_value_total update, which changes the store order */
            U16_AT(obj, 4) = 255;
            return;
        }
        return;
    case 3:
        timer3 = obj->timer;
        timer3--;
        obj->timer = timer3;
        if ((s16)timer3 < 0) {
            obj->timer = 31;
            obj->state++;
        }
        call_result = func_80240810(falling_object_update_address, motion, score_bounce_motion_data, &town_motion_state);
        if (call_result != 0) {
            scene_value_total = valuep[obj->kind] * 1000 + scene_value_total;
            /* BYTES: the state is stored through a computed address; a member store is scheduled across the scene_value_total update, which changes the store order */
            U16_AT(obj, 4) = 255;
            return;
        }
        return;
    case 4:
        if (func_80240810(falling_object_update_address, motion, score_bounce_motion_data, &town_motion_state) != 0) {
            scene_value_total = valuep[obj->kind] * 1000 + scene_value_total;
            /* BYTES: the state is stored through a computed address; a member store is scheduled across the scene_value_total update, which changes the store order */
            S16_AT(obj, 4) = 255;
        }
        if ((obj->timer >> 2) & 1) {
            part->flags |= 0x80;
        } else {
            part->flags &= 0xFF7F;
        }
        timer4 = obj->timer;
        timer4--;
        obj->timer = timer4;
        if ((s16)timer4 > 0) {
            return;
        }
        obj->state = 255;
        return;
    case 255:
        func_8023FB18(obj->motion_node);
        /* BYTES: the node header flag (the word before the body) is stored through a computed address; a member store is scheduled across the scene_object_flags update, which changes the store order */
        U16_AT(obj, -2) |= 0x8000;
        scene_object_flags |= 0x8000;
        return;
    }
}
