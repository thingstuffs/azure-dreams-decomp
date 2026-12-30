#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/direction.h"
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
#include "dungeon/spell/casting_and_effect_loading.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"
#include "dungeon/monster/glacier/direction_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Updates the actor's hop animation and finishes the timed movement at its destination tile. */
void update_glacier_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    u16 facing_flags;
    s32 move_frames;
    s32 target_x;
    s32 position_component;
    s32 height;
    s32 height_offset;
    s32 frame_count;
    s32 actor_flags;
    DungeonGlobalStatus *dungeon_status;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, glacier_hop_takeoff_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_data.height = 0;
        body->action_phase++;
                        /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        body->height_offset.value -= body->action_data.height;
        sprite->scale_x = ONE * 3 / 4;
        sprite->scale_y = ONE * 5 / 4;
        move_frames = body->action_count;
        if (move_frames != 0) {
            target_x = sprite->tile_x;
            position_component = position->x.w.i;
            target_x <<= TILE_SHIFT;
            position_component -= TILE_SIZE / 2;
            position->velocity_x.v = ((target_x - position_component) << 16) / move_frames;

            position_component = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - position_component) << 16) /
                body->action_count;
            body->action_data.height =
                (-rsin(body->action_count * (ANGLE_HALF_TURN / HOP_FRAMES))) << 9;
        }

        height = body->height_offset.value;
        height_offset = body->action_data.height;
        height += height_offset;
        frame_count = --body->action_count;
        body->height_offset.value = height;
        if (frame_count < 0) {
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
            sprite->scale_x = ONE * 5 / 4;
            sprite->scale_y = ONE * 3 / 4;
            SELECT_VIEW_FRAMES(sprite, glacier_hop_landing_frames, actor->creature.facing);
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

    position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
    sprite->scale_x = ONE;
    sprite->scale_y = ONE;
    spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
    advance_status_timers(actor);

    dungeon_status = &g_dungeon_status;
    if (dungeon_status->activity_counts.parts.pending_movement_count != 0) {
        dungeon_status->activity_counts.parts.pending_movement_count--;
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
        body->action_callback.handler = update_glacier_turn;
        on_actor_status_updated(actor);
    }
}
