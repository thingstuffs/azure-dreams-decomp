#include "common.h"
#include "slus.h"
#include "slus/imports.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"


struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"

#include "dungeon/actor.h"
#include "shared/actor_status_flags.h"



/* Updates object callbacks, motion, sprite direction, and height. */
void update_actor_facing_and_lifecycle(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *part)
{
    s32 object_flags;
    u32 update_flags = g_dungeon_status.flags;
    ActorRecord *secondary = body;
    ActorActionHandler callback;
    s16 direction;
    s16 direction_index;
    s32 part_flags;
    s32 adjusted_flags;
    s16 target_height;
    u16 old_height;

    if (update_flags & 0x2000) {
        ActorActionHandler early_callback = body->unk_8C.handler;
        if (early_callback == actor_motion_resume_address) {
            early_callback(body, motion, part, body);
            return;
        } else {
            body->movement_queue_state &= 0x7F;
        }
        return;
    }

    if (refresh_actor_facing_and_lifecycle(body, motion, part, body) != 0) {
        return;
    }

    callback = body->unk_8C.handler;
    if (callback != 0) {
        callback(body, motion, part, body);
    }
    actor_facing_callbacks[body->action_id](body, motion, part, body);

    if (body->tail.scratch.damage.fade_complete == 0) {
        part->color.c.r += 4;
        part->color.c.g += 4;
        part->color.c.b += 4;
        if (part->color.c.r >= 0x40) {
            body->tail.scratch.damage.fade_complete = 1;
        }
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    body->height_offset.value += motion->velocity_z.v;

    part_flags = part->flags;
    adjusted_flags = part_flags & SPRITE_OFFSCREEN;
    if (!adjusted_flags) {
        direction = ((g_game_work.view.camera_rotation.parts.viewAngle + secondary->facing + 0x100) >> 9);
        direction &= 7;
        direction_index = direction;
        if (body->sprite_direction != direction_index) {
            select_record_entry_and_value(part,
                ((void **)body->unk_A4.address)[direction_index],
                part->frame_index);
            body->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction_index] != 0) {
            adjusted_flags = part->flags | SPRITE_FLIP_X;
            part->flags = adjusted_flags;
            apply_monster_koyaw_data(secondary->flags1C, &part->color.c.r);
        } else {
            adjusted_flags = part->flags & ~SPRITE_FLIP_X;
            part->flags = adjusted_flags;
            apply_monster_koyaw_data(secondary->flags1C, &part->color.c.r);
        }

        if (!(secondary->flags1C & ACTOR_PARALYZED)) {
            if (!(part->flags & 0x40)) {
                advance_sprite_animation_and_textures(part);
            }
        } else {
            part->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            secondary->flags1C &= 0xFFFBFFFF;
        }

        if (secondary->flags1C & 0x40000) {
            if (!(part->flags & 0x40)) {
                u16 phase = body->unk_9E;
                body->unk_9E = phase + 1;
                body->unk_A0.value += rsin((s16)phase * 0xAA) << 5;
            }

            if (!(body->action_state_flags & 8)) {
                s32 min_height = -0x20;
                s16 height;
                sample_terrain_surface_height(((u16) motion->x.w.i), ((u16) motion->y.w.i),
                    secondary->ground_height - 0x20);
                height = body->height_offset.parts.high;
                if (min_height < height) {
                    body->height_offset.parts.high -= 8;
                }
                else if (height < -0x28) {
                    body->height_offset.parts.high += 8;
                }
            }
        } else {
            s32 height_adjustment = body->unk_A0.value;
            body->unk_9E = 0;
            body->unk_A0.value = 0;
            body->height_offset.value -= height_adjustment;
            if (!(body->action_state_flags & 8)) {
                target_height = sample_terrain_surface_height(((u16) motion->x.w.i),
                    ((u16) motion->y.w.i),
                    secondary->ground_height - 0x20) -
                    secondary->ground_height;
                old_height = body->height_offset.parts.high;
                if (body->height_offset.parts.high < target_height) {
                    body->height_offset.parts.high = old_height + 8;
                    if (target_height < body->height_offset.parts.high) {
                        body->height_offset.parts.high = target_height;
                    }
                } else {
                    body->height_offset.parts.high = target_height;
                }
            }
        }
    } else {
        adjusted_flags = part_flags & SPRITE_ANIM_PAUSED;
        if (adjusted_flags) {
            adjusted_flags = part_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            adjusted_flags = part_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        part->flags = adjusted_flags;
    }

    object_flags = secondary->flags1C;
    if (object_flags & ACTOR_REFRESH_GROUND) {
        adjusted_flags = object_flags & ACTOR_REFRESH_GROUND_CLEAR_MASK;
        secondary->flags1C = adjusted_flags;
        target_height = sample_terrain_surface_height(
            (part->tile_x << 6) | 0x20,
            (part->tile_y << 6) | 0x20,
            secondary->ground_height - 0x20);
        if (target_height < 0x200) {
            body->height_offset.parts.high += secondary->ground_height - target_height;
            secondary->ground_height = target_height;
        }
    }

    motion->z.w.i = secondary->ground_height +
        body->height_offset.parts.high - body->unk_A0.parts.high;
    part->flags |= 0x40;
}
