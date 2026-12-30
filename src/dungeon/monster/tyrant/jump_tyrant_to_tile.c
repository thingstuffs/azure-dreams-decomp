#include "shared/actor_status_flags.h"
/* A second version of another jump routine. Its height, action_work, is at +0xA0 (the other uses +0xA8), and it uses launch speed 0xFFE80000 and gravity 0x60000 instead of 0xFFEE0000 and 0x40000. */
#include "common.h"
#include "dungeon/actor.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"

#include "dungeon/actor/spend_actor_mp_api.h"

#include "dungeon/data.h"
#include "dungeon/monster/tyrant_frames.h"
#include "dungeon/monster/tyrant/spawn.h"
#include "dungeon/monster/tyrant/update_tyrant_actor.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Wait for the animation before launching, but count down even while waiting. At timeout, centre Tyrant, pay the
 * step cost, advance statuses and check for a trap. */
void update_tyrant_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u16 facing_aux;
    s32 frames_left;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, tyrant_slot_f_hop_start_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        position->velocity_z.v = WORLD_UNITS(-24);
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_work.height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        frames_left = body->action_timer;
        body->height_offset.value -= body->action_work.height;
        if (frames_left != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;

            position->velocity_x.v = ((target_x - current_x) << 16) / frames_left;
            target_y = tile_origin(sprite->tile_y);
            current_y = position->y.w.i - TILE_SIZE / 2;

            position->velocity_y.v = ((target_y - current_y) << 16) /
                                     body->action_timer;
            body->action_work.height += position->velocity_z.v;
            position->velocity_z.v += WORLD_UNITS(6);
        }
        body->height_offset.value += body->action_work.height;
        if (body->action_timer < 2) {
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
            SELECT_VIEW_FRAMES(sprite, tyrant_slot_f_landing_direction_frames, actor->creature.facing);
            body->action_phase++;
        }
    /* fallthrough */
    default:
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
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

finish:
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_tyrant_turn;
            on_actor_status_updated(actor);
        }
    }
}
