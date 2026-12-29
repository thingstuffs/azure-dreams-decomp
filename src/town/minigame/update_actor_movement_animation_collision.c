#include "common.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "shared/audio_commands.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/menu.h"
#include "town/minigame.h"
#include "town/scene/object.h"
#include "town/data.h"


static __inline__ void reset_mole_sprite(SpriteFrameState *anim)
{
    anim->frame_entry = minigame_sprite_entries;
    anim->source = minigame_sprite_entries[0].source;
    anim->frame_index = 0;
    anim->frame_ticks = 0;
}

/* Move the mole to its hole, let it surface and score a hit on overlap before it escapes. */
void update_actor_movement_animation_collision(MoleActorBody *actor, ObjectPosition *motion, SpriteFrameState *anim)
{
    MoleGameController *owner = actor->controller;
    u16 scale_x[6] = { 0x200, 0x600, 0xC00, 0x1400, 0x2000, 0x1800 };
    u16 scale_y[6] = { 0x2800, 0x2000, 0x1400, 0xC00, 0x600, 0xA00 };
    s32 delay_roll_or_speed;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    actor->ticks--;
    owner->flags |= MOLE_GAME_MOLE_ALIVE;

    switch (actor->phase) {
    case MOLE_BEGIN:
    {
        s32 duration;
        delay_roll_or_speed = rand() & 0xF;
        if (owner->spawns_left >= 25) {
            delay_roll_or_speed = rand() & 7;
        } else if (owner->spawns_left >= 19) {
            if (delay_roll_or_speed < 3) {
                delay_roll_or_speed = -rand() & 3;
            } else if (delay_roll_or_speed < 5) {
                delay_roll_or_speed = (rand() % 23) + 44;
            }
        } else if (owner->spawns_left >= 7) {
            if (delay_roll_or_speed < 4) {
                delay_roll_or_speed = -rand() & 3;
            } else if (delay_roll_or_speed < 8) {
                delay_roll_or_speed = (rand() % 23) + 44;
            }
        } else if (delay_roll_or_speed < 6) {
            delay_roll_or_speed = -rand() & 3;
        } else if (delay_roll_or_speed < 7) {
            delay_roll_or_speed = (rand() % 23) + 44;
        }
        duration = delay_roll_or_speed + 14;
        actor->ticks = duration;
        actor->duration = duration;
        motion->velocity_y.v = WORLD_UNITS(-64) / actor->ticks;
        if (actor->hole < MOLE_FIRST_RIGHT_PATH) {
            anim->flags |= SPRITE_FLIP_X;
        }
        if (actor->hole & MOLE_PATH_ENDS_ALONG_X) {
            anim->depth_bias = -0x100;
            motion->velocity_y.v = -motion->velocity_y.v;
        } else {
            anim->depth_bias = -0x40;
            select_record_entry_and_value(anim, mogura_vertical_frames, 0);
        }
        actor->phase = MOLE_TUNNEL_1;
        break;
    }

    case MOLE_TUNNEL_1:
    {
        if (actor->ticks <= 0) {
            motion->velocity_y.v = 0;
            actor->ticks = actor->duration * 2;
            motion->velocity_x.v = WORLD_UNITS(128) / actor->ticks;
            if (actor->hole < MOLE_FIRST_RIGHT_PATH) {
                motion->velocity_x.v = -motion->velocity_x.v;
            }
            select_record_entry_and_value(anim, mogura_horizontal_frames, 0);
            actor->phase = MOLE_TUNNEL_2;
        }
        break;
    }

    case MOLE_TUNNEL_2:
    {
        if (actor->ticks <= 0) {
            u16 hole;
            hole = actor->hole;
            actor->ticks = actor->duration;
            delay_roll_or_speed = WORLD_UNITS(-64) / actor->ticks;
            if ((hole & MOLE_PATH_ENDS_ALONG_X)) {
                s32 x_speed;
                if ((s16)hole == MOLE_PATH_LEFT_HORIZONTAL) {
                    x_speed = delay_roll_or_speed;
                } else {
                    x_speed = -delay_roll_or_speed;
                }
                motion->velocity_x.v = x_speed;
                motion->velocity_y.v = 0;
            } else {
                motion->velocity_x.v = 0;
                motion->velocity_y.v = delay_roll_or_speed;
            }
            actor->phase = MOLE_TUNNEL_3;
        }
        break;
    }

    case MOLE_TUNNEL_3:
        if (actor->ticks <= 0) {
            motion->velocity_x.v = motion->velocity_y.v = 0;
            motion->y.v += WORLD_UNITS(-4);
            reset_mole_sprite(anim);
            if (rand() & 7) {
                actor->ticks = 16;
                actor->ticks = actor->duration;
                motion->velocity_z.v = (-0x700000 - motion->z.v) / actor->ticks;
                actor->phase = MOLE_RISE;
            } else {
                s32 height_offset;
                s32 height_delta;
                actor->ticks = 12;
                height_offset = (rand() & 0xFF) << 12;
                height_delta = motion->z.v + 0x580000;
                motion->velocity_z.v = (height_offset - height_delta) / actor->ticks;
                actor->phase = MOLE_PEEP;
            }
        }
        break;

    case MOLE_RISE:
        if (motion->z.v <= WORLD_UNITS(-88) && !(actor->flags & MOLE_CAN_BE_HIT)) {
            anim->depth_bias = 0;
            actor->interaction_script = "\x01";
            actor->flags |= MOLE_CAN_BE_HIT;
            init_scene_node_mode_1(&actor->scene, motion, minigame_actor_bounds);
            owner->moles_surfaced++;
        }
        if (actor->ticks == 3) {
            reset_mole_sprite(anim);
        }
        if (actor->ticks <= 0) {
            motion->velocity_z.v = 0;
            actor->phase = MOLE_UP;
            actor->ticks = actor->duration * 2 + 20;
        }
        break;

    case MOLE_PEEP:
        if (actor->ticks <= 0) {
            actor->ticks = 6;
            motion->velocity_z.v = (-0x280000 - motion->z.v) / actor->ticks;
            actor->phase = MOLE_PEEP_BACK;
        }
        break;

    case MOLE_PEEP_BACK:
        if (actor->ticks <= 0) {
            actor->ticks = 8;
            motion->velocity_z.v = (-0x700000 - motion->z.v) / actor->ticks;
            actor->phase = MOLE_RISE;
        }
        break;

    case MOLE_UP:
        if (actor->ticks <= 0) {
            u16 hole;

            if (actor->hole & MOLE_PATH_ENDS_ALONG_X) {
                select_record_entry_and_value(anim, mogura_horizontal_frames, 0);
            } else {
                anim->depth_bias = 0x40;
                select_record_entry_and_value(anim, mogura_vertical_frames, 0);
            }
            actor->flags &= ~MOLE_CAN_BE_HIT;
            owner->flags &= ~MOLE_GAME_NONE_MISSED;
            actor->ticks = 8;
            hole = actor->hole;
            delay_roll_or_speed = -0x80000;
            if (hole & MOLE_PATH_ENDS_ALONG_X) {
                s32 x_speed;
                if ((s16)hole != MOLE_PATH_LEFT_HORIZONTAL) {
                    x_speed = 0x80000;
                } else {
                    x_speed = delay_roll_or_speed;
                }
                motion->velocity_x.v = x_speed;
                motion->velocity_y.v = 0;
            } else {
                motion->velocity_x.v = 0;
                motion->velocity_y.v = delay_roll_or_speed;
            }
            actor->phase = MOLE_LEAVE;
        }
        break;

    case MOLE_LEAVE:
        if (actor->ticks <= 0) {
            unlink_scene_list_node(actor);
            if (actor->spawn_entry != 0) {
                actor->spawn_entry->active = 0;
            }
            unlink_node_if_registered(actor);
            NODE_MARK_REMOVE(actor);
        }
        break;

    case MOLE_HIT:
        if (actor->ticks == 1) {
            SD_Call(AUDIO_PICK_UP);
        }
        if (actor->ticks < 6) {
            anim->scale_x = scale_x[actor->ticks];
            anim->scale_y = scale_y[actor->ticks];
        }
        if (actor->ticks <= 0) {
            actor->phase = MOLE_LEAVE;
        }
        break;

    }
    advance_sprite_animation_and_textures(anim);
    if ((actor->flags & MOLE_CAN_BE_HIT) && test_three_axis_box_overlap(minigame_actor_bounds, motion)) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        actor->controller->score++;
        actor->flags &= ~MOLE_CAN_BE_HIT;
        reset_mole_sprite(anim);
        actor->ticks = 14;
        actor->phase = MOLE_HIT;
    }
}
