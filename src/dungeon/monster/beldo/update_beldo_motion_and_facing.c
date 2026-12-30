#include "dungeon/actor.h"
#include "shared/game_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "engine/object.h"
#include "engine/graphics/sprite_animation.h"
#include "engine/texture.h"
#include "dungeon/monster/beldo.h"
#include "sdk/libc.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"

/* Runs Beldo's frame: queues beldo_effect_pool_script once no action is pending, then runs turn, action and facing.
 * In script 1 Beldo sinks toward the height kept in velocity_z, in script 2 it rises to about Z -0x3F0. */
void update_beldo_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *actor = body;
    u16 previous_turn_updates;
    u16 view_direction;
    void *call_entity;
    void *call_motion;
    SpriteFrameState *call_sprite;
    s32 previous_turns;
    s32 pending_turn_updates;
    ActorActionHandler callback;
    ActorActionHandler active_callback;
    s16 floor_height;
    s32 target_height;
    s32 height;
    s32 height_gap;
    s32 next_z;
    u16 log_flags;
    s32 height_delta;
    s32 current_z;
    ActorRecord *familiar;
    SpriteFrameState *familiar_sprite;

    if (actor->tail.scratch.beldo.script_queued == 0 &&
        (s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0) {
        actor->tail.scratch.beldo.script_queued = 1;
        queue_pool_service_script(beldo_effect_pool_script);
        actor->creature.pending_turn_updates = 0;
        actor->action_phase = 0;
    }

    log_flags = *(&GAME_STATE->log.head.flags);
    if (log_flags & 8) {
        s32 slot_index;
        for (slot_index = 1; slot_index >= 0; slot_index--) {
            familiar = dungeon_player_actor->actor.tail.player.familiars[slot_index];
            if (familiar != NULL) {
                familiar_sprite = NODE_HEADER(familiar)->sprite;
                familiar_sprite->flags &= ~SPRITE_UPDATED_THIS_FRAME;
            }
        }
    }

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        callback = body->action_callback.handler;
        if (callback == update_beldo_turn) {
            callback(body, position, sprite, actor);
            return;
        }
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    call_entity = body;
    call_motion = position;
    call_sprite = sprite;
    previous_turn_updates = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(call_entity, call_motion, call_sprite, actor) != 0) {
        return;
    }

    active_callback = body->action_callback.handler;
    if (active_callback != NULL) {
        active_callback(body, position, sprite, actor);
    }
    beldo_callbacks[body->action_id](body, position, sprite, actor);

    previous_turns = previous_turn_updates << 16;
    pending_turn_updates = actor->creature.pending_turn_updates;
    previous_turns >>= 16;
    if (previous_turns != pending_turn_updates) {
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    view_direction = VIEW_DIRECTION(actor->creature.facing);
    if (body->sprite_direction != view_direction) {
        u8 *facing_frames = sprite->frameTable;
        set_sprite_group_frame(sprite,
                               facing_frames[view_direction],
                               sprite->frame_index);
        body->sprite_direction = view_direction;
    }

    sprite->flags &= ~SPRITE_FLIP_X;
    apply_actor_status_tint(actor->creature.state_flags, &sprite->color);

    if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
        if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
            advance_sprite_animation_and_textures(sprite);
        }
    } else {
        sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
    }

    if (body->tail.scratch.beldo.script_index == 1) {
        target_height = position->velocity_z.w.i;
        height = position->z.w.i;
        current_z = (u16)position->z.w.i;
        if (target_height > height) {
            height_gap = target_height - height;
            height_gap = abs(height_gap);
            if (height_gap >= 101) {
                next_z = current_z + 8;
                position->z.w.i = next_z;
            } else {
                height_delta = position->velocity_z.v;
                current_z = position->z.v;
                height_delta -= current_z;
                height_delta = abs(height_delta);
                current_z += height_delta / 10;
                position->z.v = current_z;
            }
        }
    }

    if (body->tail.scratch.beldo.script_index == 2 && position->z.w.i >= -1007) {
        position->z.w.i -= 4;
    }

    if (actor->creature.state_flags & ACTOR_REFRESH_GROUND) {
        actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
        floor_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                     actor->creature.ground_height - HEIGHT_STEP);
        if (floor_height < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high += actor->creature.ground_height - floor_height;
            actor->creature.ground_height = floor_height;
        }
    }

    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
