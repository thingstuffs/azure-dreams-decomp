#include "shared/actor_status_flags.h"
#include "dungeon/monster/ifrit_frames.h"
#include "common.h"
#include "shared/vector.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"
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


#include "dungeon/monster/ifrit.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"

/* Updates an actor's jump motion, landing animation, and completion state. */
void hop_ifrit_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    HopScaleTable frame_path;
    u16 facing_result;
    s32 frames_left;
    s32 current_y;
    s32 actor_flags;
    DungeonGlobalStatus *global_counter;

    frame_path = ifrit_hop_scale_pairs;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (body->action_timer < 8) {
            body->action_state_flags |= ACTION_NO_GRAVITY;
            position->velocity_z.v = -0x120000;
            actor->flags1C &= ~ACTOR_GROUNDED;
            body->action_work.height = 0; body->action_phase++;
        }
        break;
    case ACTOR_HOP_AIRBORNE:
        frames_left = body->action_timer;
        body->height_offset.value -= body->action_work.height;
        if (frames_left != 0) {
            s32 target_x;
            s32 current_x;

            target_x = sprite->tile_x;
            current_x = position->x.w.i;
            target_x <<= 6;
            current_x -= TILE_SIZE / 2;
            position->velocity_x.v =
                ((target_x - current_x) << 16) / frames_left;
            current_y = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v =
                (((sprite->tile_y << 6) - current_y) << 16) /
                body->action_timer;
            body->action_work.height += position->velocity_z.v;
            position->velocity_z.v += 0x40000;
        }
        body->height_offset.value += body->action_work.height;
        if (body->action_timer < 3) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                        /* fall through */
    case ACTOR_HOP_LAND:
        if (actor->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            sprite->frameTable = ifrit_direction_frames;
            select_sprite_entry(
                sprite,
                ifrit_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase++;
        }
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 4);
        advance_status_timers(actor);

        global_counter = &g_dungeon_status;
        if (global_counter->activity_counts.parts.pending_movement_count != 0) {
            global_counter->activity_counts.parts.pending_movement_count--;
        }

        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (actor->action_flags & ACTOR_ACTION_PENDING) {
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                    &facing_result);
            }
        }

        if (check_actor_floor_trap(sprite, actor) <= 0) {
            return;
        }
        body->action_callback.address = ifrit_action_resume_address;
        on_actor_status_updated(actor);
    }
    sprite->scale_x = frame_path.point[body->action_timer].x;
    sprite->scale_y = frame_path.point[body->action_timer].y;
}
