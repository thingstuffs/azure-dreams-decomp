#include "common.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "slus/imports.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/item.h"
#include "engine/texture.h"
#include "dungeon/actor.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"

/* Updates actor callbacks, facing, movement, and floor contact. */
void update_manoeva_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *actor = body;
    s16 previous_turn_updates;
    s16 view_direction;
    s32 direction;
    ActorActionHandler callback;
    u16 sprite_flags;
    s16 floor_height;
    s16 ground_height;
    u8 action_id;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback;

        early_callback = body->action_callback.handler;
        if (early_callback == update_manoeva_turn) {
            early_callback(body, position, sprite, body);
        } else {
            body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }

    previous_turn_updates = body->creature.pending_turn_updates;
    action_id = body->action_id;
    if (action_id != MANOEVA_STATE_TRANSFORM && action_id != MANOEVA_STATE_REAPPEAR) {
        if (refresh_actor_facing_and_lifecycle(body, position, sprite, body) != 0) {
            return;
        }
    }

    callback = body->action_callback.handler;
    if (callback != NULL) {
        callback(body, position, sprite, actor);
    }

    manoeva_callbacks[body->action_id](body, position, sprite, actor);

    if (previous_turn_updates != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        s32 direction_sector;

        direction_sector =
            (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
            DIRECTION_SHIFT;
        direction = direction_sector & DIRECTION_MASK;
        view_direction = direction;

        if (body->sprite_direction != view_direction) {
            u8 *direction_frames = sprite->frameTable;
            set_sprite_group_frame(sprite, direction_frames[view_direction],
                                   sprite->frame_index);
            body->sprite_direction = direction;
        }

        if (dir_sprite_flag[view_direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }

        if (!((actor->creature.state_flags) & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }

        apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
    } else {
        sprite->flags = (sprite_flags & SPRITE_ANIM_PAUSED)
                            ? (sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED)))
                            : (sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (body->action_state_flags & ACTION_NO_GRAVITY) {
        body->fall_ticks = 0;
    } else {
        position->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    }

    body->height_offset.v += position->velocity_z.v;

    if (!(body->action_state_flags & ACTION_NO_LANDING)) {
        floor_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                     actor->creature.ground_height - HEIGHT_STEP);
        if (floor_height < TERRAIN_NO_FLOOR) {
            ground_height = actor->creature.ground_height;
            if (body->height_offset.w.i + ground_height < floor_height) {
                actor->creature.state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (floor_height >= ground_height) {
                    body->height_offset.v = 0;
                } else {
                    body->height_offset.w.i = floor_height - actor->creature.ground_height;
                }

                position->velocity_z.v = 0;
                body->fall_ticks = 0;
                actor->creature.state_flags |= ACTOR_GROUNDED;
            }

            if ((actor->creature.state_flags) & ACTOR_REFRESH_GROUND) {
                actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
                floor_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                             actor->creature.ground_height - HEIGHT_STEP);
                body->height_offset.w.i +=
                    actor->creature.ground_height - floor_height;
                actor->creature.ground_height = floor_height;
            }
        } else {
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
        }
    } else {
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    position->z.w.i =
        actor->creature.ground_height + body->height_offset.w.i;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
