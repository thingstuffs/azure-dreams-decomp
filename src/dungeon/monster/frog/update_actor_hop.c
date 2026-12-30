#include "dungeon/monster/frog/turns_movement_and_floor_contact.h"
#include "shared/actor_status_flags.h"
#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/player/object.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Hop to the tile center and restore the facing animation on landing. When time runs out, spend step MP, advance
 * status timers and check for a trap. */
void update_frog_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    u16 facing_flags[2];
    SpriteSourceEntry **animation_table;
    s32 frames_left;
    s32 target_x;
    s32 velocity_x;
    s32 target_y;
    s32 actor_flags;
    s32 current_x;
    s32 current_y;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        body->action_state_flags |= ACTION_NO_GRAVITY;
        position->velocity_z.v = WORLD_UNITS(-16);
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_data.height = 0;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        frames_left = body->action_timer;
        body->height_offset.value -= body->action_data.height;
        if (frames_left != 0) {
            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;
            velocity_x = ((target_x - current_x) << 16) / frames_left;
            current_y = position->y.w.i - TILE_SIZE / 2;
            position->velocity_x.v = velocity_x;
            target_y = tile_origin(sprite->tile_y);
            position->velocity_y.v = ((target_y - current_y) << 16) / body->action_timer;
            body->action_data.height += position->velocity_z.v;
            position->velocity_z.v += WORLD_UNITS(9) / 2;
        }
        body->height_offset.value += body->action_data.height;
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
            animation_table = actor_action_frames;
            sprite->frameTable = animation_table;
            select_record_entry_and_value(sprite, animation_table[VIEW_DIRECTION(actor->creature.facing)], 0);
            body->action_phase++;
        }
    /* fallthrough */
    default:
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
            if (!(actor_flags & ACTOR_PLAYER_SIDE)) {
                if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
                    if (actor_flags & ACTOR_PLAYER_AWARE) {
                        actor->creature.facing = get_rounded_facing_and_rounding_flag(
                            sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                            &facing_flags[0]);
                    }
                }
            }
            if (check_actor_floor_trap(sprite, actor) > 0) {
                body->action_callback.handler = update_frog_turn;
                on_actor_status_updated(actor);
            }
        }
    }
}
