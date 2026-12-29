#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/actor_status_flags.h"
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
#include "dungeon/item.h"
#include "dungeon/monster/ghosh.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Hop Ghosh to its tile center. When the action timer expires, face the player if Ghosh is an aware opponent with
 * clear sight and no confusion, then check for a trap. */
void update_movement_and_directional_animation(ActorRecord *body, ObjectPosition *motion,
                                                SpriteFrameState *sprite, ActorRecord *entity) {
    u16 facing_flags;
    s32 move_ticks;
    s32 target_x;
    s32 current_x;
    s32 current_y;
    s32 entity_flags;
    u16 action_flags;
    void *current_anims;
    u8 *anims;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        body->action_state_flags |= ACTION_NO_GRAVITY;
        entity->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_work.height = 0;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->action_count;
        body->height_offset.value -= body->action_work.height;
        if (move_ticks != 0) {
            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v = ((target_x - current_x) << 0x10) / move_ticks;
            current_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v = ((tile_origin(sprite->tile_y) - current_y)
                << 0x10) / body->action_count;
            body->action_work.height = (0 - rsin(body->action_count * (ANGLE_HALF_TURN / HOP_FRAMES)))
                << 0xA;
        }
        body->height_offset.value += body->action_work.height;
        body->action_count--;
        if (body->action_count < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            entity->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }
    /* fallthrough */
    case ACTOR_HOP_LAND:
        if (entity->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            body->action_phase++;
        }
        break;
    case ACTOR_HOP_RECOVER:
        if (body->tail.scratch.ghosh.phase == GHOSH_INITIAL_STANCE) {
            current_anims = sprite->frameTable;
            anims = ghosh_idle_direction_frames;
            if (current_anims != anims) {
                SELECT_VIEW_FRAMES(sprite, anims, entity->creature.facing);
            }
        } else {
            current_anims = sprite->frameTable;
            anims = ghosh_post_scene_idle_direction_frames;
            if (current_anims != anims) {
                SELECT_VIEW_FRAMES(sprite, anims, entity->creature.facing);
            }
        }
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        advance_status_timers(entity);
        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        }
        entity_flags = entity->creature.state_flags;
        if (entity_flags & ACTOR_PLAYER_SIDE) {
            action_flags = entity->creature.action_flags;
            if (action_flags & ACTOR_ACTION_PENDING) {
                entity->creature.action_flags = action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else {
            if (!(entity_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
                if (entity_flags & ACTOR_PLAYER_AWARE) {
                    entity->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
                }
            }
        }
        if (check_actor_floor_trap(sprite, entity) > 0) {
            body->action_callback.handler = update_main_actor_action_and_facing;
            on_actor_status_updated(entity);
        }
    }
}

