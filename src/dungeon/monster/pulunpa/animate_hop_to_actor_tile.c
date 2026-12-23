#include "shared/actor_status_flags.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor.h"
#include "dungeon/monster/pulunpa.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "sdk/libgte.h"
#include "dungeon/monster/pulunpa_direction_frames.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"




/* Animate a hop to the actor's tile and finish the action when its timer expires. */
void animate_hop_to_actor_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 target_distance;
    s32 tile_origin_y;
    s32 hop_frames;
    s32 actor_flags;
    u16 action_timer;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frameTable = pulunpa_hop_takeoff_frames;
            select_sprite_entry(
                sprite,
                pulunpa_hop_takeoff_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_state_flags |= ACTION_NO_GRAVITY;
            actor->flags1C &= ~ACTOR_GROUNDED;
            body->action_count = 5;
            body->action_work.height = 0;
            body->action_phase++;
        } else {
            break;
        }
                        /* fallthrough */

    case ACTOR_HOP_AIRBORNE:
        hop_frames = body->action_count;
        body->height_offset.value =
            body->height_offset.value - body->action_work.height;
        if (hop_frames != 0) {
            motion->velocity_x.v =
                (((sprite->tile_x << 6) -
                  ({ motion->x.w.i - TILE_SIZE / 2; })) <<
                 0x10) /
                hop_frames;
            motion->velocity_y.v =
                (((sprite->tile_y << 6) -
                  (tile_origin_y = motion->y.w.i - TILE_SIZE / 2)) <<
                 0x10) /
                body->action_count;
            body->action_work.height =
                (-rsin(body->action_count * 0x199)) << 9;
        }
        body->height_offset.value =
            body->height_offset.value + body->action_work.height;
        body->action_count--;
        if (body->action_count < 0) {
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
            set_record_integer_tile_center(motion, sprite->tile_x,
                          sprite->tile_y);
            sprite->frameTable = pulunpa_hop_landing_frames;
            select_sprite_entry(
                sprite,
                pulunpa_hop_landing_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase++;
        }

    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x,
                      sprite->tile_y);
        spend_actor_mp(actor, 4);
        advance_status_timers(actor);
        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        }
        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            u16 status_flags;

            status_flags = actor->action_flags;
            if (status_flags & ACTOR_ACTION_PENDING) {
                actor->action_flags = status_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &target_distance);
            }
        }
        apply_poison_damage(actor, motion);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = pulunpa_action_resume_address;
            on_actor_status_updated(actor);
        }
    }
}
