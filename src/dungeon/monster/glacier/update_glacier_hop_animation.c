#include "shared/actor_status_flags.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor.h"
#include "dungeon/monster/glacier.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"
#include "dungeon/monster/glacier/direction_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"




/* Updates the actor's hop animation and finishes the timed movement at its destination tile. */
void update_glacier_hop_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 direction_aux;
    s32 move_frames;
    s32 target_x;
    s32 position_component;
    s32 height;
    s32 height_offset;
    s32 frame_count;
    s32 action_timer;
    s32 actor_flags;
    DungeonGlobalStatus *global_base;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        sprite->frameTable = glacier_hop_takeoff_frames;
        select_sprite_entry(
            sprite,
            glacier_hop_takeoff_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->flags1C &= ~ACTOR_GROUNDED;
        body->action_count = 5;
        body->action_data.height = 0;
        body->action_phase++;
                        /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        body->height_offset.value -= body->action_data.height;
        sprite->scale_x = 0xC00;
        sprite->scale_y = 0x1400;
        move_frames = body->action_count;
        if (move_frames != 0) {
            target_x = sprite->tile_x;
            position_component = motion->x.w.i;
            target_x <<= 6;
            position_component -= TILE_SIZE / 2;
            motion->velocity_x.v = ((target_x - position_component) << 16) / move_frames;

            position_component = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v =
                (((sprite->tile_y << 6) - position_component) << 16) /
                body->action_count;
            body->action_data.height =
                (-rsin(body->action_count * 0x199)) << 9;
        }

        height = body->height_offset.value;
        height_offset = body->action_data.height;
        height += height_offset;
        frame_count = --body->action_count;
        body->height_offset.value = height;
        if (frame_count < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                        /* fallthrough */
    case ACTOR_HOP_LAND:
        if (actor->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            sprite->scale_x = 0x1400;
            sprite->scale_y = 0xC00;
            sprite->frameTable = glacier_hop_landing_frames;
            select_sprite_entry(
                sprite,
                glacier_hop_landing_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase++;
        }
        break;
    case ACTOR_HOP_RECOVER:
        sprite->scale_x = ONE;
        sprite->scale_y = ONE;
        break;
    }

    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }

    motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    sprite->scale_x = ONE;
    sprite->scale_y = ONE;
    spend_actor_mp(actor, 4);
    advance_status_timers(actor);

    global_base = &g_dungeon_status;
    if (global_base->activity_counts.parts.pending_movement_count != 0) {
        global_base->activity_counts.parts.pending_movement_count--;
    }

    actor_flags = actor->flags1C;
    if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (actor->action_flags & ACTOR_ACTION_PENDING) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
        if (actor_flags & ACTOR_PLAYER_AWARE) {
            actor->facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &direction_aux);
        }
    }

    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_glacier_actor_behavior;
        on_actor_status_updated(actor);
    }
}
