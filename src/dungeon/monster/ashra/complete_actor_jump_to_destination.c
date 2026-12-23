#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor.h"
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
#include "dungeon/data.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/monster/ashra.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"



/* Updates a jump toward the destination tile and completes movement when its timer expires. */
void complete_actor_jump_to_destination(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 facing_aux;
    s32 frames_left;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        sprite->frameTable = ashra_frame_set_1;
        select_sprite_entry(
            sprite,
            ashra_frame_set_1[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        motion->velocity_z.v = -0x120000;
        actor->flags1C &= ~ACTOR_GROUNDED;
        body->tail.scratch.ashra.jump_height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        frames_left = body->action_timer;
        body->height_offset.value -= body->tail.scratch.ashra.jump_height;
        if (frames_left != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = sprite->tile_x << 6;
            current_x = motion->x.w.i - TILE_SIZE / 2;

            motion->velocity_x.v = ((target_x - current_x) << 16) / frames_left;
            target_y = sprite->tile_y << 6;
            current_y = motion->y.w.i - TILE_SIZE / 2;

            motion->velocity_y.v = ((target_y - current_y) << 16) /
                body->action_timer;
            body->tail.scratch.ashra.jump_height += motion->velocity_z.v;
            motion->velocity_z.v += 0x40000;
        }
        body->height_offset.value += body->tail.scratch.ashra.jump_height;
        if (body->action_timer < 2) {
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
            sprite->frameTable = ashra_frame_set_2;
            select_sprite_entry(
                sprite,
                ashra_frame_set_2[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase++;
        }
    /* fallthrough */
    default:
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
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

finish:
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = ashra_action_continuation_address;
            on_actor_status_updated(actor);
        }
    }
}
