#include "common.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "slus.h"
#include "dungeon/actor.h"
#include "engine/texture.h"
#include "dungeon/item.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/monster/pulunpa_action_data.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"

/* Updates monster facing, runs actor callbacks, and applies movement and floor height corrections. */
void update_pulunpa_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *actor = body;
    s32 direction;
    s16 direction_copy;
    s16 previous_turn_updates;
    ActorActionHandler callback;
    u16 sprite_flags;
    s16 floor_height;
    s16 ground_height;
    s16 direction_index;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback;

        early_callback = body->action_callback.handler;
        if (early_callback == dispatch_monster_actions_without_special ||
            early_callback == update_pulunpa_turn) {
            early_callback(body, position, sprite, body);
        } else {
            body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }

    previous_turn_updates = body->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(body, position, sprite, body) != 0) {
        return;
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        direction = VIEW_DIRECTION(body->creature.facing);
        direction_index = direction;
        direction_copy = direction;

        if (body->sprite_direction != direction_index) {
            u8 *direction_frames = sprite->frameTable;
            if (direction_frames != NULL) {
                set_sprite_group_frame(sprite, direction_frames[direction_index], sprite->frame_index);
            }
            body->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction_copy] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }

        if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }

        apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
    } else {
        if (sprite_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
    }

    callback = body->action_callback.handler;
    if (callback != NULL) {
        callback(body, position, sprite, actor);
    }

    if (body->action_data.bytes[3]) {
        pulunpa_alternate_action_handlers[body->action_id](body, position, sprite, actor);
    } else {
        pulunpa_default_action_handlers[body->action_id](body, position, sprite, actor);
    }

    if (previous_turn_updates != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (body->action_state_flags & ACTION_NO_GRAVITY) {
        body->fall_ticks = 0;
    } else {
        position->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    }

    body->height_offset.value += position->velocity_z.v;

    if (!(body->action_state_flags & ACTION_NO_LANDING)) {
        floor_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                     actor->creature.ground_height - HEIGHT_STEP);
        if (floor_height < TERRAIN_NO_FLOOR) {
            ground_height = actor->creature.ground_height;
            if (body->height_offset.parts.high + ground_height < floor_height) {
                /* Clears the bit in the 16-bit word action_state_flags, where it is not kept; no effect. */
                body->action_state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (floor_height >= ground_height) {
                    body->height_offset.value = 0;
                } else {
                    body->height_offset.parts.high = floor_height - actor->creature.ground_height;
                }

                position->velocity_z.v = 0;
                actor->creature.state_flags |= ACTOR_GROUNDED;
                body->fall_ticks = 0;
            }
            if (actor->creature.state_flags & ACTOR_REFRESH_GROUND) {
                actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
                floor_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                             actor->creature.ground_height - HEIGHT_STEP);
                body->height_offset.parts.high += actor->creature.ground_height - floor_height;
                actor->creature.ground_height = floor_height;
            }
        } else {
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
        }
    } else {
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    position->z.w.i = actor->creature.ground_height + body->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
