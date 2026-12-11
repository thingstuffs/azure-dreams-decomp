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



/* Updates actor movement, animation, and collision through its timed states. */
void update_actor_movement_animation_collision(MoleActorBody *actor, ObjectPosition *motion, SpriteFrameState *anim)
{
    MoleGameController *owner = actor->controller;
    HalfTable scale_x = mogura_hit_scale_x_table;
    HalfTable scale_y = mogura_hit_scale_y_table;
    s32 duration_roll;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    actor->ticks--;
    owner->flags |= 1;

    switch (actor->phase) {
    case 0:
    {
        s32 duration;
        duration_roll = rand() & 0xF;
        if (owner->countdown >= 25) {
            duration_roll = rand() & 7;
        } else if (owner->countdown >= 19) {
            if (duration_roll < 3) {
                duration_roll = -rand() & 3;
            } else if (duration_roll < 5) {
                duration_roll = (rand() % 23) + 44;
            }
        } else if (owner->countdown >= 7) {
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
        actor->ticks = duration;
        actor->duration = duration;
        motion->velocity_y.v = -0x400000 / actor->ticks;
        if (actor->hole < 2) {
            anim->flags |= 1;
        }
        if (actor->hole & 1) {
            anim->depth_bias = -0x100;
            motion->velocity_y.v = -motion->velocity_y.v;
        } else {
            anim->depth_bias = -0x40;
            select_record_entry_and_value(anim, mogura_vertical_frames, 0);
        }
        actor->phase = 1;
        break;
    }

    case 1:
    {
        s32 initial_duration;
        if (actor->ticks <= 0) {
            motion->velocity_y.v = 0;
            initial_duration = actor->duration;
            actor->ticks = initial_duration * 2;
            motion->velocity_x.v = 0x800000 / (s16)(initial_duration * 2);
            if (actor->hole < 2) {
                motion->velocity_x.v = -motion->velocity_x.v;
            }
            select_record_entry_and_value(anim, mogura_horizontal_frames, 0);
            actor->phase = 2;
        }
        break;
    }

    case 2:
    {
        s32 duration;
        if (actor->ticks <= 0) {
            s32 initial_duration;
            u16 actor_type;
            initial_duration = (u16)actor->duration;
            actor_type = actor->hole;
            actor->ticks = initial_duration;
            {
                duration_roll = -0x400000 / actor->ticks;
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
            actor->phase = 3;
        }
        break;
    }

    case 3:
        if (actor->ticks <= 0) {
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            motion->y.v += -0x40000;
            anim->frame_entry = minigame_sprite_entries;
            anim->source = minigame_sprite_entries[0].source;
            anim->frame_index = 0;
            anim->frame_ticks = 0;
            if (rand() & 7) {
                actor->ticks = 16;
                actor->ticks = actor->duration;
                motion->velocity_z.v = (-0x700000 - motion->z.v) / actor->ticks;
                actor->phase = 4;
            } else {
                s32 height_offset;
                s32 height_delta;
                actor->ticks = 12;
                height_offset = (rand() & 0xFF) << 12;
                height_delta = motion->z.v + 0x580000;
                motion->velocity_z.v = (height_offset - height_delta) / actor->ticks;
                actor->phase = 5;
            }
        }
        break;

    case 4:
        if (motion->z.v <= -0x580000 && !(actor->flags & 2)) {
            anim->depth_bias = 0;
            actor->surfaced_data = D_800200FC;
            actor->flags |= 2;
            init_scene_node_mode_1(actor, motion, minigame_actor_bounds);
            owner->rate++;
        }
        if (actor->ticks == 3) {
            anim->frame_entry = minigame_sprite_entries;
            anim->source = minigame_sprite_entries[0].source;
            anim->frame_index = 0;
            anim->frame_ticks = 0;
        }
        if (actor->ticks <= 0) {
            motion->velocity_z.v = 0;
            actor->phase = 7;
            actor->ticks = actor->duration * 2 + 20;
        }
        break;

    case 5:
        if (actor->ticks <= 0) {
            actor->ticks = 6;
            motion->velocity_z.v = (-0x280000 - motion->z.v) / actor->ticks;
            actor->phase = 6;
        }
        break;

    case 6:
        if (actor->ticks <= 0) {
            actor->ticks = 8;
            motion->velocity_z.v = (-0x700000 - motion->z.v) / actor->ticks;
            actor->phase = 4;
        }
        break;

    case 7:
        if (actor->ticks <= 0) {
            if (actor->hole & 1) {
                select_record_entry_and_value(anim, mogura_horizontal_frames, 0);
            } else {
                anim->depth_bias = 0x40;
                select_record_entry_and_value(anim, mogura_vertical_frames, 0);
            }
            actor->flags &= ~2;
            owner->flags &= ~4;
            actor->ticks = 8;
            {
                u16 actor_type = actor->hole;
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
            actor->phase = 8;
        }
        break;

    case 8:
        if (actor->ticks <= 0) {
            unlink_scene_list_node(actor);
            if (actor->active_flag != 0) {
                *actor->active_flag = 0;
            }
            unlink_node_if_registered(actor);
            NODE_HEADER(actor)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;

    case 9:
        if (actor->ticks == 1) {
            SD_Call(0x511);
        }
        if (actor->ticks < 6) {
            anim->scale_x = scale_x.value[actor->ticks];
            anim->scale_y = scale_y.value[actor->ticks];
        }
        if (actor->ticks <= 0) {
            actor->phase = 8;
        }
        break;

    }
    advance_sprite_animation_and_textures(anim);
    if ((actor->flags & 2) && test_three_axis_box_overlap(minigame_actor_bounds, motion)) {
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        actor->controller->score++;
        actor->flags &= ~2;
        anim->frame_entry = minigame_sprite_entries;
        anim->source = minigame_sprite_entries[0].source;
        anim->frame_index = 0;
        anim->frame_ticks = 0;
        actor->ticks = 14;
        actor->phase = 9;
    }
}
