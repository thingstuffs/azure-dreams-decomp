#include "shared/sprite_frame_state.h"
#include "common.h"
#include "slus/imports.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"

#include "shared/entity.h"
#include "shared/dungeon_trail_views.h"
#include "engine/texture.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/monster/kraken.h"
#include "dungeon/data.h"
#include "dungeon/monster/kraken_frames.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"

/* The hop follows the animation, but Kraken tracks the floor even when the sprite has already advanced. */
#define UPDATE_KRAKEN_HOVER(body, motion, sprite, ground_z) { \
    if (!((sprite)->flags & SPRITE_UPDATED_THIS_FRAME)) { \
        const u8 *frames = (sprite)->frameTable; \
        if (frames == kraken_direction_frames) { \
            (body)->tail.scratch.kraken.height_offset.v = 0; \
        } else if (frames == kraken_hop_direction_frames) { \
            (body)->action_work.parts.ticks++; \
            if ((sprite)->frame_index == 0 && (sprite)->frame_ticks == 1) { \
                (body)->action_work.parts.ticks = 0; \
                (body)->tail.scratch.kraken.height_offset.v = 0; \
            } \
            if ((body)->action_work.parts.ticks < 5) { \
                (body)->tail.scratch.kraken.height_offset.v += -0x33333; \
            } else { \
                (body)->tail.scratch.kraken.height_offset.v += 0x12492; \
            } \
        } \
    } \
    if (!((body)->action_state_flags & ACTION_NO_GRAVITY)) { \
        s16 ground_offset = sample_terrain_surface_height((motion)->x.w.i, (motion)->y.w.i, \
            (ground_z) - HEIGHT_STEP) - \
            (ground_z); \
        if ((body)->height_offset.parts.high > (ground_offset + HOVER_HEIGHT)) { \
            (body)->height_offset.parts.high -= HOVER_STEP; \
        } else if ((body)->height_offset.parts.high < (ground_offset + HOVER_HEIGHT - HOVER_BAND)) { \
            (body)->height_offset.parts.high += HOVER_STEP; \
        } \
    } \
}

/* Update actor callbacks, movement, sprite direction, and terrain-relative height. */
void update_kraken_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *actor_base = body;
    ActorActionHandler update_callback;
    ActorActionHandler handler;
    s16 floor_offset;
    s16 view_direction;
    s16 tile_height;
    s32 onscreen_actor_flags;
    s32 offscreen_actor_flags;
    s32 actor_flags;
    s16 previous_turn_updates;
    u16 sprite_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorRecord *actor = body;
        handler = body->action_callback.handler;
        if (handler == &update_kraken_turn) {
            handler(actor, position, sprite, actor);
            return;
        }
        body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    previous_turn_updates = body->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(body, position, sprite, body) == 0) {
        update_callback = body->action_callback.handler;
        if (update_callback != NULL) {
            update_callback(body, position, sprite, body);
        }
        ((s32(**)(void *, void *, void *, void *)) & kraken_action_handlers)
            [body->action_id](body, position, sprite, body);
        if (previous_turn_updates != body->creature.pending_turn_updates) {
            try_move_actor_to_valid_position(body, position, sprite, body);
        }
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        if (!(body->creature.state_flags & ACTOR_HOVERING) &&
            !(body->action_state_flags & ACTION_NO_GRAVITY)) {
            position->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
            body->fall_ticks++;
        } else {
            body->fall_ticks = 0;
        }

        body->height_offset.value += position->velocity_z.v;
        sprite_flags = sprite->flags;
        if (!(sprite_flags & SPRITE_OFFSCREEN)) {
            view_direction = VIEW_DIRECTION(actor_base->creature.facing);
            if (body->sprite_direction != view_direction) {
                u8 *facing_frames = sprite->frameTable;
                set_sprite_group_frame(sprite,
                                       facing_frames[view_direction],
                                       sprite->frame_index);
                body->sprite_direction = view_direction;
            }
            if (dir_sprite_flag[view_direction] != 0) {
                sprite->flags |= SPRITE_FLIP_X;
            } else {
                sprite->flags &= ~SPRITE_FLIP_X;
            }
            apply_actor_status_tint(actor_base->creature.state_flags, &sprite->color);
            if (!(actor_base->creature.state_flags & ACTOR_PARALYZED)) {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                    advance_sprite_animation_and_textures(sprite);
                }
            } else {
                sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
                actor_base->creature.state_flags &= ~ACTOR_HOVERING;
            }
            onscreen_actor_flags = actor_base->creature.state_flags & ~ACTOR_GROUNDED;
            actor_base->creature.state_flags = onscreen_actor_flags;
            if (onscreen_actor_flags & ACTOR_HOVERING) {
                UPDATE_KRAKEN_HOVER(body, position, sprite, actor_base->creature.ground_height);
            } else {
                s32 height_adjustment = body->tail.scratch.kraken.height_offset.v;
                body->tail.scratch.kraken.unk_A8 = 0;
                body->tail.scratch.kraken.height_offset.v = 0;
                body->height_offset.value -= height_adjustment;
                if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                    floor_offset = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                                 actor_base->creature.ground_height - HEIGHT_STEP) -
                                   actor_base->creature.ground_height;
                    if (floor_offset < body->height_offset.parts.high) {
                        body->height_offset.parts.high = floor_offset;
                        body->fall_ticks = 0;
                        position->velocity_z.v = 0;
                        actor_base->creature.state_flags |= ACTOR_GROUNDED;
                    }
                }
            }
        } else {
            if (sprite_flags & SPRITE_ANIM_PAUSED) {
                sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
            } else {
                sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
            }
            offscreen_actor_flags = actor_base->creature.state_flags & ~ACTOR_GROUNDED;
            actor_base->creature.state_flags = offscreen_actor_flags;
            if (!(offscreen_actor_flags & ACTOR_HOVERING)) {

                s32 height_adjustment = body->tail.scratch.kraken.height_offset.v;
                body->tail.scratch.kraken.unk_A8 = 0;
                body->tail.scratch.kraken.height_offset.v = 0;
                body->height_offset.value -= height_adjustment;
                if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                    floor_offset = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                                 actor_base->creature.ground_height - HEIGHT_STEP) -
                                   actor_base->creature.ground_height;
                    if (floor_offset < body->height_offset.parts.high) {
                        body->height_offset.parts.high = floor_offset;
                        body->fall_ticks = 0;
                        position->velocity_z.v = 0;
                        actor_base->creature.state_flags |= ACTOR_GROUNDED;
                    }
                }
            } else {
                UPDATE_KRAKEN_HOVER(body, position, sprite, actor_base->creature.ground_height);
            }
        }
        actor_flags = actor_base->creature.state_flags;
        if (actor_flags & ACTOR_REFRESH_GROUND) {
            actor_base->creature.state_flags = actor_flags & ~ACTOR_REFRESH_GROUND;
            tile_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                        tile_center(sprite->tile_y),
                                                        actor_base->creature.ground_height - HEIGHT_STEP);
            if (tile_height < TERRAIN_NO_FLOOR) {
                body->height_offset.parts.high += actor_base->creature.ground_height - tile_height;
                actor_base->creature.ground_height = tile_height;
            }
        }
        position->z.w.i = body->tail.scratch.kraken.height_offset.w.i +
                          (actor_base->creature.ground_height + body->height_offset.parts.high);
        sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
    }
}
