#include "common.h"
#include "slus/imports.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "engine/texture.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/monster/barong.h"


struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"
extern s16 sample_terrain_surface_height(u16, u16, s16);



/* Updates actor behavior, facing, movement, and floor contact. */
void update_barong_motion_and_facing(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorRecord *actor = body;
    u16 direction;
    u32 direction_copy;
    ActorActionHandler callback;
    u16 monster_flags;
    s16 floor_height;
    s16 actor_height;
    s16 direction_index;

    if (g_dungeon_status.flags & 0x2000) {
        ActorActionHandler first_callback;

        first_callback = body->unk_8C.handler;
        if (first_callback == barong_action_resume_address) {
            first_callback(body, motion, sprite, body);
        } else {
            body->movement_queue_state &= 0x7F;
        }
        return;
    }

    direction = body->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(body, motion, sprite, body) != 0) {
        return;
    }

    if (body->flags14 & 0x00800000) {
        if (body->action_id != 0x17) {
            body->flags14 = (u32)(body->flags14 & (0xFF7FFFFF));
            wait_for_barong_activity(body, motion, sprite, body);
        }
    }

    callback = body->unk_8C.handler;
    if (callback != 0) {
        callback(body, motion, sprite, actor);
    }

    barong_callbacks[body->action_id](body, motion, sprite, actor);

    if ((s16)direction != actor->pending_turn_updates) {
        try_move_actor_to_valid_position(body, motion, sprite, actor);
    }

    monster_flags = sprite->flags;
    if (!(monster_flags & SPRITE_OFFSCREEN)) {
        s32 angle_sector;

        angle_sector =
            (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
        direction = angle_sector & 7;
        direction_index = direction;
        direction_copy = direction;

        if (body->sprite_direction != direction_index) {
            u8 *tile_map = sprite->frameTable;
            if (tile_map != 0) {
                select_indirect_table_entry(sprite, tile_map[direction_index],
                              sprite->frame_index);
            }
            body->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction_copy] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }

        if (!(actor->flags1C & ACTOR_PARALYZED)) {
            if (!(sprite->flags & 0x40)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }

        apply_monster_koyaw_data(actor->flags1C, &sprite->color.c.r);
    } else {
        sprite->flags =
            (monster_flags & SPRITE_ANIM_PAUSED) ? (monster_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED))) : (monster_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (body->action_state_flags & 8) {
        body->fall_ticks = 0;
    } else {
        motion->velocity_z.v += (body->fall_ticks) * 0x14000;
        body->fall_ticks++;
    }

    body->height_offset.value += motion->velocity_z.v;

    if (!(body->action_state_flags & 4) && (floor_height = sample_terrain_surface_height(motion->x.w.i,
                              motion->y.w.i,
                              (s16)(actor->ground_height - 0x20))) < 0x200) {
        actor_height = actor->ground_height;
        if (body->height_offset.parts.high + actor_height < floor_height) {
            actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        } else if (floor_height >= actor_height) {
            body->height_offset.value = 0;
            motion->velocity_z.v = 0;
            actor->flags1C |= ACTOR_GROUNDED;
            body->fall_ticks = 0;
        } else {
            body->height_offset.parts.high = floor_height - actor->ground_height;
            motion->velocity_z.v = 0;
            actor->flags1C |= ACTOR_GROUNDED;
            body->fall_ticks = 0;
        }
        if (actor->flags1C & ACTOR_REFRESH_GROUND) {
            actor->flags1C &= ACTOR_REFRESH_GROUND_CLEAR_MASK;
            floor_height = sample_terrain_surface_height(
                (sprite->tile_x << 6) | 0x20,
                (sprite->tile_y << 6) | 0x20,
                (s16)(actor->ground_height - 0x20));
            body->height_offset.parts.high +=
                actor->ground_height - floor_height;
            actor->ground_height = floor_height;
        }
    } else {
        actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
    }
    motion->z.w.i =
        actor->ground_height + body->height_offset.parts.high;
    sprite->flags |= 0x40;

}
