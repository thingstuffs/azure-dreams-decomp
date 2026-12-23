#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/monster/weadog.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"


/* Moves the actor to its tile with a hop and completes the timed action. */
void advance_weadog_hop(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 facing_aux;
    s32 move_ticks;
    s32 actor_flags;
    s32 target_x;
    s32 position_x;
    s32 position_y;
    u16 action_timer;
    u8 *anim_table;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        body->action_count--;
        if (body->action_count != 0) {
            break;
        }

        sprite->frameTable = weadog_frame_set_7;
        select_sprite_entry(
            sprite,
            weadog_frame_set_7[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->flags1C &= ~ACTOR_GROUNDED;
        body->action_count = 5;
        body->action_work.height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->action_count;
        body->height_offset.value -= body->action_work.height;
        if (move_ticks != 0) {
            target_x = sprite->tile_x;
            position_x = motion->x.w.i;
            target_x <<= 6;
            position_x -= TILE_SIZE / 2;
            motion->velocity_x.v = ((target_x - position_x) << 16) / move_ticks;

            position_y = motion->y.w.i;
            position_y -= TILE_SIZE / 2;
            motion->velocity_y.v =
                (((sprite->tile_y << 6) - position_y) << 16) /
                body->action_count;
            body->action_work.height =
                (-rsin(body->action_count * 0x199)) << 10;
        }

        body->height_offset.value += body->action_work.height;
        body->action_count--;
        if (body->action_count < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }

    /* fallthrough */
    case ACTOR_HOP_LAND:
        if (actor->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

            sprite->frameTable = weadog_landing_direction_frames;
            select_sprite_entry(
                sprite,
                weadog_landing_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase++;
        }
        break;

    case ACTOR_HOP_RECOVER:
        anim_table = weadog_frame_set_3;
        if (sprite->frameTable != anim_table) {
            sprite->frameTable = anim_table;
            select_sprite_entry(
                sprite,
                anim_table[VIEW_DIRECTION(actor->facing)],
                0);
        }

    /* fallthrough */
    default:
        break;
    }

    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }

    motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(actor, 4);
    advance_status_timers(actor);

    if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
        g_dungeon_status.activity_counts.parts.pending_movement_count--;
    }

    actor_flags = actor->flags1C;
    if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (actor->action_flags & ACTOR_ACTION_PENDING) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
        if (actor_flags & ACTOR_PLAYER_AWARE) {
            actor->facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_aux);
        }
    }

    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = weadog_action_resume_address;
        on_actor_status_updated(actor);
    }
}
