#include "dungeon/monster/killer.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/direction.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/player/object.h"
#include "sdk/libgte.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

struct SpriteFrameState;

/* Moves Killer one step with a hop onto the tile; at the end of the step spends its MP, advances status timers and
 * checks for a floor trap. */
void update_killer_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u16 facing_flags[1];
    s32 direction_index;
    u32 entity_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if ((sprite->flags & SPRITE_ANIM_DONE) == 0) {
            break;
        }
        sprite->frameTable = killer_hop_direction_frames;
        direction_index =
            (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
            DIRECTION_SHIFT;
        select_sprite_entry(sprite, killer_hop_direction_frames[direction_index & DIRECTION_MASK], 0);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_data.halves.low = HOP_FRAMES;
        body->action_work.height = 0;
        body->action_phase++;
                        /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        body->height_offset.value -= body->action_work.height;
        if (body->action_data.halves.low != 0) {
            s32 target_x;
            s32 x_origin;
            s32 x_velocity;
            s32 y_origin;

            target_x = tile_origin(sprite->tile_x);
            x_origin = position->x.w.i - TILE_SIZE / 2;
            x_velocity = ((target_x - x_origin) << 16) /
                         body->action_data.halves.low;
            y_origin = position->y.w.i - TILE_SIZE / 2;
            position->velocity_x.v = x_velocity;
            position->velocity_y.v = ((tile_origin(sprite->tile_y) - y_origin) << 16) /
                                     body->action_data.halves.low;
            body->action_work.height = -rsin(body->action_data.halves.low * (ANGLE_HALF_TURN / HOP_FRAMES)) << 10;
        }
        body->height_offset.value += body->action_work.height;
        body->action_data.halves.low--;
        if (body->action_data.halves.low < 0) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            body->height_offset.value = 0;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                        /* fallthrough */
    case ACTOR_HOP_LAND:
        if ((actor->creature.state_flags & ACTOR_GROUNDED) == 0) {
            break;
        }
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        sprite->frameTable = killer_landing_direction_frames;
        direction_index =
            (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
            DIRECTION_SHIFT;
        select_sprite_entry(sprite, killer_landing_direction_frames[direction_index & DIRECTION_MASK], 0);
        body->action_phase++;
        break;
    default:
        break;
    }

    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }

    position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
    advance_status_timers(actor);

    if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
        g_dungeon_status.activity_counts.parts.pending_movement_count -= 1;
    }

    entity_flags = actor->creature.state_flags;
    if ((entity_flags & ACTOR_PLAYER_SIDE) != 0) {
        if ((actor->creature.action_flags & ACTOR_ACTION_PENDING) != 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if ((entity_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) == 0) {
        if ((entity_flags & ACTOR_PLAYER_AWARE) != 0) {
            actor->creature.facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                reference_tile_object.tile_y, facing_flags);
        }
    }

    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_killer_turn;
        on_actor_status_updated(actor);
    }
}
