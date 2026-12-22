#include "dungeon/actor.h"
#include "shared/game_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "engine/object.h"
#include "engine/texture.h"
#include "dungeon/monster/beldo.h"
#include "sdk/libc.h"



extern void advance_sprite_animation_and_textures();
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"



/* Updates actor behavior, movement, facing, and height. */
void update_actor_movement_and_height(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    ActorRecord *actor = body;
    u16 state_direction;
    void *call_entity;
    void *call_motion;
    void *call_monster;
    s32 saved_state;
    s32 current_state;
    s32 view_angle;
    ActorActionHandler callback;
    ActorActionHandler active_callback;
    s16 floor_height;
    s32 target_height;
    s32 height;
    s32 height_gap;
    u16 global_flags;
    s32 height_delta;
    s32 height_fixed;
    ActorRecord *linked_body;
    SpriteFrameState *record;

    if (actor->tail.scratch.beldo.script_queued == 0 && (s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0) {
        actor->tail.scratch.beldo.script_queued = 1;
        queue_pool_service_script(beldo_effect_pool_script);
        actor->pending_turn_updates = 0;
        actor->action_phase = 0;
    }

    global_flags = *(&GAME_STATE->log.head.flags);
    if (global_flags & 8) {
        s32 slot_index;
        for (slot_index = 1; slot_index >= 0; slot_index--) {
            linked_body = dungeon_actor_ring_anchor->tail.player.familiars[slot_index];
            if (linked_body != 0) {
                record = NODE_HEADER(linked_body)->sprite;
                record->flags &= ~SPRITE_UPDATED_THIS_FRAME;
            }
        }
    }

    if (g_dungeon_status.flags & 0x2000) {
        callback = body->action_callback.handler;
        if (callback == update_beldo_turn_action) {
            callback(body, position, sprite, actor);
            return;
        }
        actor->movement_queue_state &= 0x7F;
        return;
    }

    call_entity = body;
    call_motion = position;
    call_monster = sprite;
    state_direction = actor->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(call_entity, call_motion, call_monster, actor) != 0) {
        return;
    }

    active_callback = body->action_callback.handler;
    if (active_callback != 0) {
        active_callback(body, position, sprite, actor);
    }
    beldo_callbacks[body->action_id](body, position, sprite, actor);

    saved_state = (s32)state_direction << 16;
    current_state = actor->pending_turn_updates;
    saved_state >>= 16;
    if (saved_state != current_state) {
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    view_angle = g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100;
    state_direction = (view_angle >> 9) & 7;
    if (body->sprite_direction != state_direction) {
        u8 *facing_frames = sprite->frameTable;
        select_indirect_table_entry(sprite,
                      facing_frames[state_direction],
                      sprite->frame_index);
        body->sprite_direction = state_direction;
    }

    sprite->flags &= ~SPRITE_FLIP_X;
    apply_monster_koyaw_data(actor->flags1C, &sprite->color.c.r);

    if (!(actor->flags1C & ACTOR_PARALYZED)) {
        if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
            advance_sprite_animation_and_textures(sprite);
        }
    } else {
        sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        actor->flags1C &= ~ACTOR_HOVERING;
    }

    if (body->tail.scratch.beldo.script_index == 1) {
        target_height = position->velocity_z.w.i;
        height = position->z.w.i;
        height_fixed = (u16)position->z.w.i;
        if (target_height > height) {
            height_gap = target_height - height;
            height_gap = abs(height_gap);
            if (height_gap >= 0x65) {
                height_gap = height_fixed + 8;
                position->z.w.i = height_gap;
            } else {
                height_delta = position->velocity_z.v;
                height_fixed = position->z.v;
                height_delta -= height_fixed;
                height_delta = abs(height_delta);
                height_fixed += height_delta / 10;
                position->z.v = height_fixed;
            }
        }
    }

    if (body->tail.scratch.beldo.script_index == 2 && position->z.w.i >= -0x3EF) {
        position->z.w.i -= 4;
    }

    if (actor->flags1C & ACTOR_REFRESH_GROUND) {
        actor->flags1C &= ACTOR_REFRESH_GROUND_CLEAR_MASK;
        floor_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                              actor->ground_height - 0x20);
        if (floor_height < 0x200) {
            body->height_offset.parts.high += actor->ground_height - floor_height;
            actor->ground_height = floor_height;
        }
    }

    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
