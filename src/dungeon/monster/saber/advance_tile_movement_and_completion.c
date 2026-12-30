#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/direction.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"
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
#include "sdk/libgte.h"

#include "dungeon/monster/saber.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/monster/path_choice.h"

/* Move Saber one step with a hop onto the tile; at the end of the step spend its MP, advance status timers and check
 * for a floor trap. */
void update_saber_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    s32 move_ticks;
    s32 target_x;
    s32 pos_x;
    s32 height;
    s32 arc_offset;
    s32 pos_y;
    s32 next_move_ticks;
    s32 actor_flags;
    u16 facing_flags;
    DungeonGlobalStatus *dungeon_status;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, saber_hop_launch_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_data.height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->action_count;
        body->height_offset.value -= body->action_data.height;
        if (move_ticks != 0) {
            target_x = sprite->tile_x;
            pos_x = position->x.w.i;
            target_x <<= TILE_SHIFT;
            pos_x -= TILE_SIZE / 2;

            position->velocity_x.v = ((target_x - pos_x) << 16) / move_ticks;

            pos_y = position->y.w.i;
            pos_y -= TILE_SIZE / 2;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - pos_y) << 16) /
                body->action_count;

            body->action_data.height =
                (-rsin(body->action_count * (ANGLE_HALF_TURN / HOP_FRAMES))) << 10;
        }

        height = body->height_offset.value;
        arc_offset = body->action_data.height;
        height += arc_offset;
        next_move_ticks = --body->action_count;
        body->height_offset.value = height;
        if (next_move_ticks < 0) {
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
            SELECT_VIEW_FRAMES(sprite, saber_hop_landing_frames, actor->creature.facing);
            body->action_phase++;
        }
        break;

    case ACTOR_HOP_RECOVER:
        if (sprite->frameTable == saber_direction_frames) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, saber_direction_frames, actor->creature.facing);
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

    actor_flags = actor->creature.state_flags;
    if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (action_pending(actor)) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
        if (actor_flags & ACTOR_PLAYER_AWARE) {
            actor->creature.facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x,
                sprite->tile_y,
                reference_tile_object.tile_x,
                reference_tile_object.tile_y,
                &facing_flags);
        }
    }
    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = saber_behavior_entry;
        on_actor_status_updated(actor);
    }
}
