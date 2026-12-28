#include "shared/direction.h"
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
#include "dungeon/level/terrain_surface_height_api.h"

/* Moves Noise through its hop, stretching it in the air; when the move timer ends, charges the step's MP and checks
 * for a floor trap. */
void update_timed_actor_movement_and_scale(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 direction_scratch;
    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
    {
        u16 next_count;

        next_count = --body->action_count;
        if ((s16)next_count > 0)
            break;
        SELECT_VIEW_FRAMES(sprite, noise_hop_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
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

        body->height_offset.value -= body->action_data.height;
        frames_left = body->action_count;
        if (frames_left != 0) {
            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v = ((target_x - current_x) << 16) / frames_left;
            current_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v = ((tile_origin(sprite->tile_y) - current_y) << 16) /
                               body->action_count;
            frames_left = body->action_count;
            body->action_data.height = (-rsin(frames_left * (ANGLE_HALF_TURN / HOP_FRAMES))) << 9;
        }

        body->height_offset.value += body->action_data.height;
        scale_frame = body->action_count;
        switch (scale_frame) {
        case 5:
            sprite->scale_x = ONE * 3 / 4;
            sprite->scale_y = ONE * 5 / 4;
            break;
        case 4:
            sprite->scale_x = ONE * 5 / 8;
            sprite->scale_y = ONE * 11 / 8;
            break;
        case 3:
            sprite->scale_x = ONE * 7 / 8;
            sprite->scale_y = ONE * 9 / 8;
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
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase += 1;
        }
    }
                    /* fall through */
    case ACTOR_HOP_LAND:
        if (actor->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            sprite->scale_x = sprite->scale_y = ONE;
            SELECT_VIEW_FRAMES(sprite, noise_landing_direction_frames, actor->creature.facing);
            body->action_phase += 1;
        }
        break;
    case ACTOR_HOP_RECOVER:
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
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0)
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else {
            if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
                if (actor_flags & ACTOR_PLAYER_AWARE) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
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
