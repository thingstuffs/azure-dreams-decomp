#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/direction.h"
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
#include "dungeon/spell/casting_and_effect_loading.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "sdk/libgte.h"
#include "dungeon/monster/pulunpa_direction_frames.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* When the current animation ends, hop to the tile centre. At timeout, pay the step cost, advance statuses, check
 * poison damage again and test for a trap. */
void update_pulunpa_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    u16 facing_flags;
    s32 target_x;
    s32 current_x;
    s32 current_y;
    s32 hop_frames;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            SELECT_VIEW_FRAMES(sprite, pulunpa_hop_takeoff_frames, actor->creature.facing);
            body->action_state_flags |= ACTION_NO_GRAVITY;
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
            body->action_count = HOP_FRAMES;
            body->action_work.height = 0;
            body->action_phase++;
        } else {
            break;
        }
                        /* fallthrough */

    case ACTOR_HOP_AIRBORNE:
        hop_frames = body->action_count;
        body->height_offset.value -= body->action_work.height;
        if (hop_frames != 0) {
            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;
            position->velocity_x.v = ((target_x - current_x) << 16) / hop_frames;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) -
                  (current_y = position->y.w.i - TILE_SIZE / 2))
                 << 16) /
                body->action_count;
            body->action_work.height =
                (-rsin(body->action_count * (ANGLE_HALF_TURN / HOP_FRAMES))) << 9;
        }
        body->height_offset.value += body->action_work.height;
        body->action_count--;
        if (body->action_count < 0) {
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
            set_record_integer_tile_center(position, sprite->tile_x,
                                           sprite->tile_y);
            SELECT_VIEW_FRAMES(sprite, pulunpa_hop_landing_frames, actor->creature.facing);
            body->action_phase++;
        }
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x,
                                       sprite->tile_y);
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        }
        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            u16 action_flags;

            action_flags = actor->creature.action_flags;
            if (action_flags & ACTOR_ACTION_PENDING) {
                actor->creature.action_flags = action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
            }
        }
        apply_poison_damage(actor, position);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_monster_actions_without_special;
            on_actor_status_updated(actor);
        }
    }
}
