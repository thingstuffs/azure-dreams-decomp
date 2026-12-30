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
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/item.h"

#include "dungeon/monster/ifrit.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

#define IFRIT_HOP_SCALE_COUNT 8

/* Updates an actor's jump motion, landing animation, and completion state. */
void update_ifrit_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    UnsignedPair16 hop_scales[IFRIT_HOP_SCALE_COUNT] = {
        { 0x1000, 0x1000 }, { 0x1194, 3500 }, { 0x1000, 0x1000 }, { 3400, 0x12C0 },
        { 3800, 0x1130 }, { 0x1000, 0x1000 }, { 0x1388, 3400 }, { 0x1194, 3800 }
    };
    u16 facing_flags;
    s32 frames_left;
    s32 current_y;
    s32 actor_flags;
    DungeonGlobalStatus *dungeon_status;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (body->action_timer < IFRIT_HOP_SCALE_COUNT) {
            body->action_state_flags |= ACTION_NO_GRAVITY;
            position->velocity_z.v = WORLD_UNITS(-18);
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
            body->action_work.height = 0;
            body->action_phase++;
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
            target_x <<= TILE_SHIFT;
            current_x -= TILE_SIZE / 2;
            position->velocity_x.v =
                ((target_x - current_x) << 16) / frames_left;
            current_y = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - current_y) << 16) /
                body->action_timer;
            body->action_work.height += position->velocity_z.v;
            position->velocity_z.v += WORLD_UNITS(4);
        }
        body->height_offset.value += body->action_work.height;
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
            SELECT_VIEW_FRAMES(sprite, ifrit_direction_frames, actor->creature.facing);
            body->action_phase++;
        }
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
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
            if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                    &facing_flags);
            }
        }

        if (check_actor_floor_trap(sprite, actor) <= 0) {
            return;
        }
        body->action_callback.handler = dispatch_monster_actions_without_special;
        on_actor_status_updated(actor);
    }
    sprite->scale_x = hop_scales[body->action_timer].x;
    sprite->scale_y = hop_scales[body->action_timer].y;
}
