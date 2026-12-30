#include "dungeon/monster/u_boat_frames.h"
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
#include "sdk/libgte.h"
#include "dungeon/data.h"

#include "dungeon/monster/u_boat.h"
#include "dungeon/item.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Hop U-Boat to the tile centre along a sine arc. When the action timer expires, charge a base 1/16 MP, advance
 * statuses and check for a floor trap. */
void update_u_boat_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    s32 actor_flags;
    u16 facing_flags;
    u8 *anim_table_2;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        anim_table_2 = uboat_timed_motion_frames;

        sprite->frameTable = anim_table_2;
        select_sprite_entry(sprite,
                            anim_table_2[VIEW_DIRECTION(actor->creature.facing)],
                            1);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->tail.scratch.u_boat.ticks = HOP_FRAMES;
        body->action_data.height = 0;
        body->action_phase++;
                        /* fallthrough */
    case ACTOR_HOP_AIRBORNE: {
        s32 move_ticks;

        move_ticks = body->tail.scratch.u_boat.ticks;
        body->height_offset.value -= body->action_data.height;
        if (move_ticks != 0) {
            s32 tile_delta;
            s32 axis_pos;

            tile_delta = sprite->tile_x << TILE_SHIFT;
            axis_pos = position->x.w.i;
            axis_pos -= TILE_SIZE / 2;
            tile_delta -= axis_pos;
            position->velocity_x.v = (tile_delta << 16) / move_ticks;

            axis_pos = position->y.w.i;
            tile_delta = tile_origin(sprite->tile_y);
            axis_pos -= TILE_SIZE / 2;
            tile_delta -= axis_pos;
            position->velocity_y.v =
                (tile_delta << 16) / body->tail.scratch.u_boat.ticks;
            body->action_data.height =
                -rsin(body->tail.scratch.u_boat.ticks * (ANGLE_HALF_TURN / HOP_FRAMES)) << 9;
        }

        body->height_offset.value += body->action_data.height;
        body->tail.scratch.u_boat.ticks--;
        if (body->tail.scratch.u_boat.ticks < 0) {
            body->height_offset.parts.high = -16;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }
    }
                        /* fallthrough */
    case ACTOR_HOP_LAND:
        if (actor->creature.state_flags & ACTOR_GROUNDED) {
            u8 *anim_table;

            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            anim_table = uboat_timed_motion_frames_alt;

            SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
            body->action_phase++;
        }
        break;
    case ACTOR_HOP_RECOVER: {
        u8 *anim_table = uboat_direction_frames;

        if (sprite->frameTable != anim_table) {
            SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
            if (body->tail.scratch.u_boat.state == 0) {
                create_owner_linked_directional_object(body, position, sprite);
            }
        }
    } break;
    }

    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }

    position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(actor, 0x10);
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

    if (check_actor_floor_trap(sprite, actor) <= 0) {
        return;
    }
    body->action_callback.handler = update_u_boat_turn;
    on_actor_status_updated(actor);
}
