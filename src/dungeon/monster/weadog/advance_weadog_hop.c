#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/direction.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/monster/weadog.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Moves the actor to its tile with a hop and completes the timed action. */
void update_weadog_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u16 facing_aux;
    s32 move_ticks;
    s32 actor_flags;
    s32 target_x;
    s32 position_x;
    s32 position_y;
    u8 *anim_table;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        body->action_count--;
        if (body->action_count != 0) {
            break;
        }

        SELECT_VIEW_FRAMES(sprite, weadog_hop_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_work.height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->action_count;
        body->height_offset.value -= body->action_work.height;
        if (move_ticks != 0) {
            target_x = sprite->tile_x;
            position_x = position->x.w.i;
            target_x <<= TILE_SHIFT;
            position_x -= TILE_SIZE / 2;
            position->velocity_x.v = ((target_x - position_x) << 16) / move_ticks;

            position_y = position->y.w.i;
            position_y -= TILE_SIZE / 2;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - position_y) << 16) /
                body->action_count;
            body->action_work.height =
                (-rsin(body->action_count * (ANGLE_HALF_TURN / HOP_FRAMES))) << 10;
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
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

            SELECT_VIEW_FRAMES(sprite, weadog_landing_direction_frames, actor->creature.facing);
            body->action_phase++;
        }
        break;

    case ACTOR_HOP_RECOVER:
        anim_table = weadog_idle_direction_frames;
        if (sprite->frameTable != anim_table) {
            SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
        }

    /* fallthrough */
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
                reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_aux);
        }
    }

    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = dispatch_monster_actions_with_special;
        on_actor_status_updated(actor);
    }
}
