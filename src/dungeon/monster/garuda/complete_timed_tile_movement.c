#include "shared/actor_status_flags.h"
#include "dungeon/monster/garuda.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/actor/state_ids.h"
#include "shared/direction.h"
#include "shared/actor_action_flags.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "sdk/libgte.h"
#include "dungeon/monster/garuda_frames.h"
#include "dungeon/monster/garuda/direction_frames.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* ActorRecord.action_phase of the flight to the next tile. After the last one only action_timer runs out. */
enum GarudaTileFlightPhase {
    GARUDA_TILE_FLIGHT_WAIT_FRAMES = 0, /* wait for the end of the running frames */
    GARUDA_TILE_FLIGHT_TAKE_OFF = 1, /* wait for the take-off frames */
    GARUDA_TILE_FLIGHT_FLY = 2, /* fly in an arc to the tile */
    GARUDA_TILE_FLIGHT_LAND = 3, /* wait for the ground, then stand on the tile centre */
};

/* Advance a timed movement animation, snap the entity to its tile, and finish the action. */
void update_garuda_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u16 facing_flags[4];
    s32 move_ticks;
    s32 target_x;
    s32 adjusted_x;
    s32 arc_base;
    s32 arc_offset;
    s32 adjusted_y;
    s32 height_offset;
    s32 next_move_ticks;
    s32 entity_flags;
    s32 facing_index;
    DungeonGlobalStatus *dungeon_status;

    switch (body->action_phase) {
    case GARUDA_TILE_FLIGHT_WAIT_FRAMES:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        sprite->frameTable = garuda_tile_move_start_frames;
        facing_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                       DIRECTION_SHIFT;
        select_sprite_entry(sprite, garuda_tile_move_start_frames[facing_index & DIRECTION_MASK], 0);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->tail.scratch.garuda.move_ticks = HOP_FRAMES;
        body->action_work.height = 0;
        body->action_phase++;
        break;
    case GARUDA_TILE_FLIGHT_TAKE_OFF:
        body->height_offset.value += 0xC0000;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        sprite->frameTable = garuda_tile_move_raised_frames;
        facing_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                       DIRECTION_SHIFT;
        select_sprite_entry(sprite, garuda_tile_move_raised_frames[facing_index & DIRECTION_MASK], 0);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->tail.scratch.garuda.move_ticks = HOP_FRAMES;
        body->action_work.height = 0;
        body->height_offset.value -= 0x400000;
        body->action_phase++;
                        /* fall through */
    case GARUDA_TILE_FLIGHT_FLY:
        move_ticks = body->tail.scratch.garuda.move_ticks;
        body->height_offset.value -= body->action_work.height;
        if (move_ticks != 0) {
            target_x = sprite->tile_x;
            adjusted_x = position->x.w.i;
            target_x <<= TILE_SHIFT;
            adjusted_x -= TILE_SIZE / 2;
            position->velocity_x.v = ((target_x - adjusted_x) << 16) / move_ticks;

            adjusted_y = position->y.w.i;
            adjusted_y -= TILE_SIZE / 2;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - adjusted_y) << 16) /
                body->tail.scratch.garuda.move_ticks;

            arc_base = (0 - rsin(body->tail.scratch.garuda.move_ticks * (ANGLE_HALF_TURN / HOP_FRAMES))) << 10;
            body->action_work.height = arc_base + (arc_base >> 1);
        }

        height_offset = body->height_offset.value;
        arc_offset = body->action_work.height;
        height_offset += arc_offset;
        next_move_ticks = --body->tail.scratch.garuda.move_ticks;
        body->height_offset.value = height_offset;
        if (next_move_ticks < 0) {

            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            sprite->frameTable = garuda_tile_move_landing_frames;
            facing_index =
                (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                DIRECTION_SHIFT;
            select_sprite_entry(sprite, garuda_tile_move_landing_frames[facing_index & DIRECTION_MASK], 0);
            body->action_phase++;
        }
                        /* fall through */
    case GARUDA_TILE_FLIGHT_LAND:
        if (!(actor->creature.state_flags & ACTOR_GROUNDED)) {
            break;
        }
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        sprite->frameTable = garuda_tile_move_landing_frames;
        facing_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                       DIRECTION_SHIFT;
        select_sprite_entry(sprite, garuda_tile_move_landing_frames[facing_index & DIRECTION_MASK], 0);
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

    dungeon_status = &g_dungeon_status;
    if (dungeon_status->activity_counts.parts.pending_movement_count != 0) {
        dungeon_status->activity_counts.parts.pending_movement_count--;
    }

    entity_flags = actor->creature.state_flags;
    if (entity_flags & ACTOR_PLAYER_SIDE) {
        if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(entity_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
        if (entity_flags & ACTOR_PLAYER_AWARE) {
            actor->creature.facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, facing_flags);
        }
    }
    body->action_callback.handler = update_garuda_turn;
    on_actor_status_updated(actor);
}
