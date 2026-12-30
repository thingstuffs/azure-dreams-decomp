#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/monster/maximum.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Launch Maximum only at eight ticks remaining and land when fewer than three remain. At timeout, charge a base
 * 5/256 MP, advance statuses and check for a trap. */
void update_maximum_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    u16 facing_flags;
    s32 jump_state;
    s32 frames_left;
    s32 entity_flags;

    jump_state = body->action_phase;
    switch (jump_state) {
    case ACTOR_HOP_TAKE_OFF:
        if (body->action_timer != 8) {
            break;
        }
        body->action_state_flags |= ACTION_NO_GRAVITY;
        position->velocity_z.v = WORLD_UNITS(-18);
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_data.height = 0;
        body->action_phase++;
                        /* fall through */
    case ACTOR_HOP_AIRBORNE:
        frames_left = body->action_timer;
        body->height_offset.value -= body->action_data.height;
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
            position->velocity_y.v = ((target_y - current_y) << 16) / body->action_timer;
            body->action_data.height += position->velocity_z.v;
            position->velocity_z.v += WORLD_UNITS(4);
        }
        body->height_offset.value += body->action_data.height;
        if (body->action_timer < 3) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                        /* fall through */
    case ACTOR_HOP_LAND:
        if (actor->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            body->action_phase++;
        }
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 5);
        advance_status_timers(actor);

        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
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
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
            }
        }

        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_monster_actions_without_special;
            on_actor_status_updated(actor);
        }
    }
}
