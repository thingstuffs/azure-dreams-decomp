#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/direction.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "sdk/libgte.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "engine/graphics.h"


struct SpriteFrameState;
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
#include "dungeon/actor/state/advance_status_timers_api.h"
struct ActorRecord; 

#include "dungeon/monster/ghosh.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Updates movement toward a tile and completes the timed action. */
void update_selfi_hop_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    u16 facing_flags;
    s32 frames_left;
    s32 next_frame;
    s32 x_step;
    s32 action_flags;
    s32 height;
    s32 y_offset;
    s32 entity_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        body->action_state_flags |= ACTION_NO_GRAVITY;
        entity->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_data.height = 0;
        body->action_phase++;
                        /* fall through */
    case ACTOR_HOP_AIRBORNE:
        frames_left = body->action_count;
        body->height_offset.value -= body->action_data.height;
        if (frames_left != 0) {
            s32 x_offset;
            x_step = sprite->tile_x;

            x_offset = motion->x.w.i;
            x_step <<= TILE_SHIFT;
            x_offset -= TILE_SIZE / 2;

            x_step = ((x_step - x_offset) << 0x10) / frames_left;
            y_offset = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_x.v = x_step;
            motion->velocity_y.v = ((tile_origin(sprite->tile_y) - y_offset) << 0x10) / body->action_count;
            body->action_data.height = (0 - rsin(body->action_count * (ANGLE_HALF_TURN / HOP_FRAMES))) << 0xA;
        }
        height = body->height_offset.value;
        height += body->action_data.height;
        next_frame = --body->action_count;
        body->height_offset.value = height;
        if (next_frame < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            entity->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                        /* fall through */
    case ACTOR_HOP_LAND:
        if (entity->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            body->action_phase++;
        }
        break;
    case ACTOR_HOP_RECOVER:
        if (sprite->frameTable != ghosh_selfi_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, ghosh_selfi_direction_frames, entity->creature.facing);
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
                    entity->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &facing_flags);
                }
            }
        }
        if (check_actor_floor_trap(sprite, entity) > 0) {
            body->action_callback.handler = dispatch_selfi_actions;
            on_actor_status_updated(entity);
        }
    }
}
