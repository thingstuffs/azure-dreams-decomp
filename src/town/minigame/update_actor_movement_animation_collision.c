#include "common.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/menu.h"
#include "town/minigame.h"
#include "town/scene/object.h"
#include "town/data.h"

typedef struct Motion {
    s32 x;
    s32 y;
    s32 z;
    s32 vx;
    s32 vy;
    s32 vz;
} Motion;

typedef struct Owner {
    u8 pad0[6];
    u16 count6;
    u16 count8;
    s16 kindA;
    u16 flagsC;
} Owner;

typedef struct Actor {
    u8 pad0[0x48];
    void *callback48;
    u8 pad4C[0x68 - 0x4C];
    s16 state68;
    u8 pad6A[0x98 - 0x6A];
    u8 *ptr98;
    u8 pad9C[0xA0 - 0x9C];
    s16 typeA0;
    s16 timerA2;
    u16 flagsA4;
    s16 initialA6;
    u8 padA8[0xAC - 0xA8];
    Owner *ownerAC;
} Actor;

typedef struct Anim {
    void *data0;
    u8 frame4;
    u8 frame5;
    s16 value6;
    void *data8;
    u8 padC[0x14 - 0xC];
    u16 flags14;
    u8 pad16[0x1C - 0x16];
    u16 scale1C;
    u16 scale1E;
} Anim;

typedef struct HalfTable {
    u16 value[6];
} HalfTable;

typedef struct AnimData {
    u8 pad0[4];
    void *data4;
    u32 pad8;
} AnimData;

extern u8 D_800F7DD4[];
extern u8 D_800F7D64[];
extern u8 D_800200FC[];
extern HalfTable D_800200E4;
extern HalfTable D_800200F0;

/* Updates actor movement, animation, and collision through its timed states. */
void update_actor_movement_animation_collision(Actor *actor, ObjectPosition *motion, SpriteFrameState *anim)
{
    Owner *owner = actor->ownerAC;
    HalfTable scale_x = D_800200E4;
    HalfTable scale_y = D_800200F0;
    s32 duration_roll;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    actor->timerA2--;
    owner->flagsC |= 1;

    switch (actor->state68) {
    case 0:
    {
        s32 duration;
        duration_roll = rand() & 0xF;
        if (owner->kindA >= 25) {
            duration_roll = rand() & 7;
        } else if (owner->kindA >= 19) {
            if (duration_roll < 3) {
                duration_roll = -rand() & 3;
            } else if (duration_roll < 5) {
                duration_roll = (rand() % 23) + 44;
            }
        } else if (owner->kindA >= 7) {
            if (duration_roll < 4) {
                duration_roll = -rand() & 3;
            } else if (duration_roll < 8) {
                duration_roll = (rand() % 23) + 44;
            }
        } else if (duration_roll < 6) {
            duration_roll = -rand() & 3;
        } else if (duration_roll < 7) {
            duration_roll = (rand() % 23) + 44;
        }
        duration = duration_roll + 14;
        actor->timerA2 = duration;
        actor->initialA6 = duration;
        motion->velocity_y.v = -0x400000 / actor->timerA2;
        if (actor->typeA0 < 2) {
            anim->flags |= 1;
        }
        if (actor->typeA0 & 1) {
            anim->depth_bias = -0x100;
            motion->velocity_y.v = -motion->velocity_y.v;
        } else {
            anim->depth_bias = -0x40;
            select_record_entry_and_value(anim, D_800F7DD4, 0);
        }
        actor->state68 = 1;
        break;
    }

    case 1:
    {
        s32 initial_duration;
        if (actor->timerA2 <= 0) {
            motion->velocity_y.v = 0;
            initial_duration = actor->initialA6;
            actor->timerA2 = initial_duration * 2;
            motion->velocity_x.v = 0x800000 / (s16)(initial_duration * 2);
            if (actor->typeA0 < 2) {
                motion->velocity_x.v = -motion->velocity_x.v;
            }
            select_record_entry_and_value(anim, D_800F7D64, 0);
            actor->state68 = 2;
        }
        break;
    }

    case 2:
    {
        s32 duration;
        if (actor->timerA2 <= 0) {
            s32 initial_duration;
            u16 actor_type;
            initial_duration = (u16)actor->initialA6;
            actor_type = actor->typeA0;
            actor->timerA2 = initial_duration;
            {
                duration_roll = -0x400000 / actor->timerA2;
            }
            {
                if ((actor_type & 1)) {
                    s32 x_speed;
                    if ((s16)actor_type == 1) {
                        x_speed = duration_roll;
                    } else {
                        x_speed = -duration_roll;
                    }
                    motion->velocity_x.v = x_speed;
                    motion->velocity_y.v = 0;
                } else {
                    motion->velocity_x.v = 0;
                    motion->velocity_y.v = duration_roll;
                }
            }
            actor->state68 = 3;
        }
        break;
    }

    case 3:
        if (actor->timerA2 <= 0) {
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            motion->y.v += -0x40000;
            anim->frame_entry = minigame_sprite_entries;
            anim->source = ((AnimData *)minigame_sprite_entries)->data4;
            anim->unk_04 = 0;
            anim->frame_ticks = 0;
            if (rand() & 7) {
                actor->timerA2 = 16;
                actor->timerA2 = actor->initialA6;
                motion->velocity_z.v = (-0x700000 - motion->z.v) / actor->timerA2;
                actor->state68 = 4;
            } else {
                s32 height_offset;
                s32 height_delta;
                actor->timerA2 = 12;
                height_offset = (rand() & 0xFF) << 12;
                height_delta = motion->z.v + 0x580000;
                motion->velocity_z.v = (height_offset - height_delta) / actor->timerA2;
                actor->state68 = 5;
            }
        }
        break;

    case 4:
        if (motion->z.v <= -0x580000 && !(actor->flagsA4 & 2)) {
            anim->depth_bias = 0;
            actor->callback48 = D_800200FC;
            actor->flagsA4 |= 2;
            init_scene_node_mode_1(actor, motion, minigame_actor_bounds);
            owner->count8++;
        }
        if (actor->timerA2 == 3) {
            anim->frame_entry = minigame_sprite_entries;
            anim->source = ((AnimData *)minigame_sprite_entries)->data4;
            anim->unk_04 = 0;
            anim->frame_ticks = 0;
        }
        if (actor->timerA2 <= 0) {
            motion->velocity_z.v = 0;
            actor->state68 = 7;
            actor->timerA2 = actor->initialA6 * 2 + 20;
        }
        break;

    case 5:
        if (actor->timerA2 <= 0) {
            actor->timerA2 = 6;
            motion->velocity_z.v = (-0x280000 - motion->z.v) / actor->timerA2;
            actor->state68 = 6;
        }
        break;

    case 6:
        if (actor->timerA2 <= 0) {
            actor->timerA2 = 8;
            motion->velocity_z.v = (-0x700000 - motion->z.v) / actor->timerA2;
            actor->state68 = 4;
        }
        break;

    case 7:
        if (actor->timerA2 <= 0) {
            if (actor->typeA0 & 1) {
                select_record_entry_and_value(anim, D_800F7D64, 0);
            } else {
                anim->depth_bias = 0x40;
                select_record_entry_and_value(anim, D_800F7DD4, 0);
            }
            actor->flagsA4 &= ~2;
            owner->flagsC &= ~4;
            actor->timerA2 = 8;
            {
                u16 actor_type = actor->typeA0;
                duration_roll = -0x80000;
                if (actor_type & 1) {
                    s32 x_speed;
                    if ((s16)actor_type != 1) {
                        x_speed = 0x80000;
                    } else {
                        x_speed = duration_roll;
                    }
                    motion->velocity_x.v = x_speed;
                    motion->velocity_y.v = 0;
                } else {
                    motion->velocity_x.v = 0;
                    motion->velocity_y.v = duration_roll;
                }
            }
            actor->state68 = 8;
        }
        break;

    case 8:
        if (actor->timerA2 <= 0) {
            unlink_scene_list_node(actor);
            if (actor->ptr98 != 0) {
                *actor->ptr98 = 0;
            }
            unlink_node_if_registered(actor);
            ((ObjectNodeHeader *)actor - 1)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;

    case 9:
        if (actor->timerA2 == 1) {
            SD_Call(0x511);
        }
        if (actor->timerA2 < 6) {
            anim->scale_x = scale_x.value[actor->timerA2];
            anim->scale_y = scale_y.value[actor->timerA2];
        }
        if (actor->timerA2 <= 0) {
            actor->state68 = 8;
        }
        break;

    }
    advance_sprite_animation_and_textures(anim);
    if ((actor->flagsA4 & 2) && test_three_axis_box_overlap(minigame_actor_bounds, motion)) {
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        actor->ownerAC->count6++;
        actor->flagsA4 &= ~2;
        anim->frame_entry = minigame_sprite_entries;
        anim->source = ((AnimData *)minigame_sprite_entries)->data4;
        anim->unk_04 = 0;
        anim->frame_ticks = 0;
        actor->timerA2 = 14;
        actor->state68 = 9;
    }
}
