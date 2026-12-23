#include "shared/actor_status_flags.h"
#include "dungeon/monster/saber_frames.h"
#include "dungeon/monster/saber.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"


/* Updates movement toward a tile, its animation phases, and action completion. */
void finish_saber_tile_hop(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 frames_left;
    s32 target_x;
    s32 pos_x;
    s32 height;
    s32 height_offset;
    s32 pos_y;
    s32 next_frame;
    s32 action_timer;
    s32 entity_flags;
    u16 target_distance;
    DungeonGlobalStatus *shared_state;
    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        sprite->frameTable = saber_slot_c_hop_launch_frames;
        select_sprite_entry(
            sprite,
            saber_slot_c_hop_launch_frames[VIEW_DIRECTION(entity->facing)],
            0);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        entity->flags1C &= ~ACTOR_GROUNDED;
        body->action_count = 5;
        body->action_data.height = 0;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        frames_left = body->action_count;
        body->height_offset.value -= body->action_data.height;
        if (frames_left != 0) {
            target_x = sprite->tile_x;
            pos_x = motion->x.w.i;
            target_x <<= 6;
            pos_x -= TILE_SIZE / 2;
            motion->velocity_x.v = ((target_x - pos_x) << 16) / frames_left;
            pos_y = motion->y.w.i;
            pos_y -= TILE_SIZE / 2;
            motion->velocity_y.v =
                (((sprite->tile_y << 6) - pos_y) << 16) /
                body->action_count;
            body->action_data.height =
                (-rsin(body->action_count * 0x199)) << 10;
        }
        height = body->height_offset.value;
        height_offset = body->action_data.height;
        height += height_offset;
        next_frame = --body->action_count;
        body->height_offset.value = height;
        if (next_frame < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            entity->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }
    /* fallthrough */
    case ACTOR_HOP_LAND:
        if (entity->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            sprite->frameTable = saber_slot_c_hop_landing_frames;
            select_sprite_entry(
                sprite,
                saber_slot_c_hop_landing_frames[VIEW_DIRECTION(entity->facing)],
                0);
            body->action_phase++;
        }
        break;
    case ACTOR_HOP_RECOVER:
        if (sprite->frameTable == saber_frame_set_5) {
            break;
        }
        sprite->frameTable = saber_frame_set_5;
        select_sprite_entry(
            sprite,
            saber_frame_set_5[VIEW_DIRECTION(entity->facing)],
            0);
    }
    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }
    motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(entity, 4);
    advance_status_timers(entity);
    shared_state = &g_dungeon_status;
    if (shared_state->activity_counts.parts.pending_movement_count != 0) {
        shared_state->activity_counts.parts.pending_movement_count--;
    }
    entity_flags = entity->flags1C;
    if (entity_flags & ACTOR_PLAYER_SIDE) {
        if (entity->action_flags & ACTOR_ACTION_PENDING) {
            entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(entity_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
        if (entity_flags & ACTOR_PLAYER_AWARE) {
            entity->facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x,
                sprite->tile_y,
                reference_tile_object.tile_x,
                reference_tile_object.tile_y,
                &target_distance);
        }
    }
    if (check_actor_floor_trap(sprite, entity) > 0) {
        body->action_callback.handler = update_saber_behavior;
        on_actor_status_updated(entity);
    }
}
