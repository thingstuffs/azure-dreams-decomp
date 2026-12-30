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

/* Update entity callbacks, appearance, movement, and floor contact. */
void update_stealth_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *call_body;
    void *call_motion;
    SpriteFrameState *call_sprite;
    ActorRecord *call_entity;
    ActorActionHandler callback;
    s16 previous_turn_updates;
    s16 direction;
    u8 flip_x;
    ActorRecord *actor = body;
    u16 sprite_flags;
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
            early_callback(body, position, sprite, body);
        } else {
            body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }

    call_body = body;
    call_motion = position;
    call_sprite = sprite;
    previous_turn_updates = body->creature.pending_turn_updates;
    call_entity = body;
    if (refresh_actor_facing_and_lifecycle(call_body, call_motion, call_sprite, call_entity) != 0) {
        return;
    }

    callback = body->action_callback.handler;
    if (callback != NULL) {
        callback(body, position, sprite, body);
    }
    stealth_callbacks[body->action_id](body, position, sprite, body);

    if (previous_turn_updates != body->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, position, sprite, body);
    }

    if ((dungeon_floor_flags & FLOOR_MONSTERS_VISIBLE) && (body->action_data.halves.low < STEALTH_REVEAL_START)) {
        if (body->action_data.halves.high != STEALTH_VISIBLE) {
            body->action_data.halves.low = STEALTH_REVEAL_START;
            body->action_data.halves.high = STEALTH_VISIBLE;
            sprite->color.word = 0;
            register_node(NODE_HEADER(body), project_sprite_chain);
        }
    }

    if (body->action_data.halves.low >= STEALTH_REVEAL_START) {
        sprite->color.word += 0x101010;
        fade_frame = body->action_data.halves.low++;
        if (fade_frame >= STEALTH_REVEAL_LAST) {
            sprite->color.word = COLOR_NEUTRAL;
            sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            sprite->clut += CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
            body->action_data.halves.low = STEALTH_REVEAL_INACTIVE;
        }
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        view_direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                         DIRECTION_SHIFT;
        direction = view_direction & DIRECTION_MASK;
        if (body->sprite_direction != direction) {
            direction_frames = sprite->frameTable;
            if (direction_frames != NULL) {
                set_sprite_group_frame(sprite, direction_frames[direction], sprite->frame_index);
            }
            body->sprite_direction = direction;
        }

        flip_x = dir_sprite_flag[direction];
        if (flip_x != 0) {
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
        sample_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                      actor->creature.ground_height - HEIGHT_STEP);
        if (sample_height < TERRAIN_NO_FLOOR) {
            base_height = actor->creature.ground_height;
            if ((body->height_offset.parts.high + base_height) < sample_height) {
                actor->creature.state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (sample_height >= base_height) {
                    body->height_offset.value = 0;
                    position->velocity_z.v = 0;
                    actor->creature.state_flags |= ACTOR_GROUNDED;
                    body->fall_ticks = 0;
                } else {
                    position->velocity_z.v = 0;
                    actor->creature.state_flags |= ACTOR_GROUNDED;
                    body->fall_ticks = 0;
                    body->height_offset.parts.high = sample_height - actor->creature.ground_height;
                }
            }
            state_flags = actor->creature.state_flags;
            if (state_flags & ACTOR_REFRESH_GROUND) {
                actor->creature.state_flags = state_flags & ~ACTOR_REFRESH_GROUND;
                sample_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                              tile_center(sprite->tile_y),
                                                              actor->creature.ground_height - HEIGHT_STEP);
                body->height_offset.parts.high += actor->creature.ground_height - sample_height;
                actor->creature.ground_height = sample_height;
            }
            position->z.w.i = actor->creature.ground_height + body->height_offset.parts.high;
            sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
            return;
        }
    }
    actor->creature.state_flags &= ~ACTOR_GROUNDED;

    position->z.w.i = actor->creature.ground_height + body->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
