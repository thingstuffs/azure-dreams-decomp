#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/dungeon_floor.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "engine/node.h"


#include "dungeon/monster/stealth.h"
#include "dungeon/item.h"
#include "engine/texture.h"
#include "dungeon/actor.h"


struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"

/* Local views retain the signed and packed accesses used by this actor update. */

/* Update entity callbacks, appearance, movement, and floor contact. */
void update_entity_callbacks_and_floor(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    void *call_state;
    void *call_motion;
    void *call_part;
    void *call_context;
    ActorActionHandler callback;
    s16 old_mode;
    s16 direction;
    u8 direction_enabled;
    ActorRecord *state_alias = body;
    u16 part_flags;
    s16 fade_frame;
    u8 *direction_frames;
    s16 sample_height;
    s16 base_height;
    s32 view_direction;
    s32 state_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback;

        early_callback = body->action_callback.handler;
        if (early_callback == dispatch_monster_actions_with_special) {
            early_callback(body, motion, sprite, body);
        } else {
            body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }

    call_state = body;
    call_motion = motion;
    call_part = sprite;
    old_mode = body->creature.pending_turn_updates;
    call_context = body;
    if (refresh_actor_facing_and_lifecycle(call_state, call_motion, call_part, call_context) != 0) {
        return;
    }

    callback = body->action_callback.handler;
    if (callback != 0) {
        callback(body, motion, sprite, body);
    }
    stealth_callbacks[body->action_id](body, motion, sprite, body);

    if (old_mode != body->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, motion, sprite, body);
    }

    if ((dungeon_floor_flags & FLOOR_MONSTERS_VISIBLE) && (body->action_data.halves.low < 0)) {
        if (body->action_data.halves.high != 0) {
            body->action_data.halves.low = 0;
            body->action_data.halves.high = 0;
            sprite->color.word = 0;
            register_node(NODE_HEADER(body), project_sprite_chain);
        }
    }

    if (body->action_data.halves.low >= 0) {
        sprite->color.word += 0x101010;
        fade_frame = body->action_data.halves.low++;
        if (fade_frame >= 9) {
            sprite->color.word = COLOR_NEUTRAL;
            sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            sprite->clut += CLUT_ROWS(2);
            body->action_data.halves.low = -1;
        }
    }

    part_flags = sprite->flags;
    if (!(part_flags & SPRITE_OFFSCREEN)) {
        view_direction = (g_game_work.view.camera_rotation.parts.viewAngle + state_alias->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        direction = view_direction & DIRECTION_MASK;
        if (body->sprite_direction != direction) {
            direction_frames = sprite->frameTable;
            if (direction_frames != 0) {
                set_sprite_group_frame(sprite, direction_frames[direction], sprite->frame_index);
            }
            body->sprite_direction = direction;
        }

        direction_enabled = dir_sprite_flag[direction];
        if (direction_enabled != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }

        if (!(state_alias->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }
        apply_actor_status_tint(state_alias->creature.state_flags, &sprite->color);
    } else {
        if (part_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = part_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = part_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (body->action_state_flags & ACTION_NO_GRAVITY) {
        body->fall_ticks = 0;
    } else {
        motion->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    }

    body->height_offset.value += motion->velocity_z.v;
    if (!(body->action_state_flags & ACTION_NO_LANDING)) {
        sample_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                      state_alias->creature.ground_height - HEIGHT_STEP);
        if (sample_height < TERRAIN_NO_FLOOR) {
            base_height = state_alias->creature.ground_height;
            if ((body->height_offset.parts.high + base_height) < sample_height) {
                state_alias->creature.state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (sample_height >= base_height) {
                    body->height_offset.value = 0;
                    motion->velocity_z.v = 0;
                    state_alias->creature.state_flags |= ACTOR_GROUNDED;
                    body->fall_ticks = 0;
                } else {
                    motion->velocity_z.v = 0;
                    state_alias->creature.state_flags |= ACTOR_GROUNDED;
                    body->fall_ticks = 0;
                    body->height_offset.parts.high = sample_height - state_alias->creature.ground_height;
                }
            }
            state_flags = state_alias->creature.state_flags;
            if (state_flags & ACTOR_REFRESH_GROUND) {
                state_alias->creature.state_flags = state_flags & ~ACTOR_REFRESH_GROUND;
                sample_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                    tile_center(sprite->tile_y),
                                             state_alias->creature.ground_height - HEIGHT_STEP);
                body->height_offset.parts.high += state_alias->creature.ground_height - sample_height;
                state_alias->creature.ground_height = sample_height;
            }
            motion->z.w.i = state_alias->creature.ground_height + body->height_offset.parts.high;
            sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
            return;
        }
    }
    state_alias->creature.state_flags &= ~ACTOR_GROUNDED;

    motion->z.w.i = state_alias->creature.ground_height + body->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;

}
