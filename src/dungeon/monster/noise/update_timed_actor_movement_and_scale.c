#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/monster/noise/update_timed_actor_movement_and_scale.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "dungeon/player/object.h"

/* Updates timed actor movement and sprite scaling, then handles completion. */
void update_timed_actor_movement_and_scale(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 direction_scratch;
    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
    {
        u16 next_count;

        next_count = --body->action_count;
        if ((s16)next_count > 0)
            break;
        sprite->frameTable = noise_hop_direction_frames;
        select_sprite_entry(sprite,
                      noise_hop_direction_frames[VIEW_DIRECTION(actor->facing)],
                      0);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->flags1C &= ~ACTOR_GROUNDED;
        body->action_count = 5;
        body->action_data.height = 0;
        body->action_phase += 1;
    }
                    /* fall through */
    case ACTOR_HOP_AIRBORNE:
    {
        s16 frames_left;
        s32 target_x;
        s32 current_x;
        s32 current_y;
        s16 scale_frame;
        u16 next_count;

        body->height_offset.value -= body->action_data.height;
        frames_left = body->action_count;
        if (frames_left != 0) {
            target_x = sprite->tile_x << 6;
            current_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v = ((target_x - current_x) << 16) / frames_left;
            current_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v = (((sprite->tile_y << 6) - current_y) << 16) /
                               body->action_count;
            frames_left = body->action_count;
            body->action_data.height = (-rsin(frames_left * 0x199)) << 9;
        }

        body->height_offset.value += body->action_data.height;
        scale_frame = body->action_count;
        switch (scale_frame) {
        case 5:
            sprite->scale_x = 0xc00;
            sprite->scale_y = 0x1400;
            break;
        case 4:
            sprite->scale_x = 0xa00;
            sprite->scale_y = 0x1600;
            break;
        case 3:
            sprite->scale_x = 0xe00;
            sprite->scale_y = 0x1200;
            break;
        case 2:
            sprite->scale_x = ONE;
            sprite->scale_y = ONE;
            break;
        }
        body->action_count--;
        if (body->action_count < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->flags1C |= ACTOR_GROUNDED;
            body->action_phase += 1;
        }
    }
                    /* fall through */
    case ACTOR_HOP_LAND:
        if (actor->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->frameTable = noise_landing_direction_frames;
            select_sprite_entry(sprite,
                          noise_landing_direction_frames[VIEW_DIRECTION(actor->facing)],
                          0);
            body->action_phase += 1;
        }
        break;
    case 3:
        sprite->scale_x = ONE;
        sprite->scale_y = ONE;
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        s32 actor_flags;

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        sprite->scale_x = ONE;
        sprite->scale_y = ONE;
        spend_actor_mp(actor, 4);
        advance_status_timers(actor);
        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0)
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (actor->action_flags & ACTOR_ACTION_PENDING) {
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else {
            if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
                if (actor_flags & ACTOR_PLAYER_AWARE) {
                    actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                                                    reference_tile_object.tile_x, reference_tile_object.tile_y,
                                                    &direction_scratch);
                }
            }
        }
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_noise_behavior;
            on_actor_status_updated(actor);
        }
    }
}
