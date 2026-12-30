#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/picket_frames.h"
#include "dungeon/actor.h"
#include "dungeon/monster/picket.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/monster/picket_movement_data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Updates Picket's hop to its tile; at the end it spends MP and resumes its behavior unless a floor trap goes off. */
void update_picket_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u16 facing_flags;
    s32 frames_left;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, picket_jump_start_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        position->velocity_z.v = WORLD_UNITS(-18);
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_work.height = 0;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        frames_left = body->action_timer;
        body->height_offset.value -= body->action_work.height;
        if (frames_left != 0) {
            position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16) / frames_left;
            position->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16) / body->action_timer;
            body->action_work.height += position->velocity_z.v;
            position->velocity_z.v += WORLD_UNITS(4);
        }
        body->height_offset.value += body->action_work.height;
        if (body->action_timer < 2) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }
    /* fallthrough */
    case ACTOR_HOP_LAND:
        if (actor->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            SELECT_VIEW_FRAMES(sprite, picket_landing_direction_frames, actor->creature.facing);
            body->action_phase++;
        }
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 3);
        advance_status_timers(actor);

        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        }

        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {

                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
            }
        }

        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_picket_turn;
            on_actor_status_updated(actor);
        }
    }
}
