#include "engine/graphics/select_sprite_entry_api.h"
#include "slus.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/direction.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"
#include "sdk/libgte.h"
#include "dungeon/monster/hikewne_frames.h"


struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"

#include "dungeon/monster/hikewne.h"
#include "dungeon/item.h"
#include "engine/texture.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"

/* Hikewne's height is kept relative to the floor. Keeping the idle bob separate lets the
 * hover correction act on the base height throughout both animations. */

/* Both idle animations share a bob counter. Each count adds ANGLE_FULL_TURN / 18 to the angle, so 18 counts make
 * about one turn. */
enum {
    HIKEWNE_BOB_TICKS = 18,
    HIKEWNE_BOB_SHIFT = 7,
    HIKEWNE_SWITCH_FRAME = 3
};

enum HikewneIdleHalf {
    HIKEWNE_IDLE_FIRST,
    HIKEWNE_IDLE_SECOND
};

static __inline__ void apply_hikewne_motion(ActorRecord *body, ObjectPosition *motion,
                                            const ActorRecord *actor)
{
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    /* An action can still move Hikewne vertically while gravity is off. */
    if (!(actor->creature.state_flags & ACTOR_HOVERING) &&
        !(body->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    } else {
        body->fall_ticks = 0;
    }
    body->height_offset.value += motion->velocity_z.v;
}

static __inline__ void update_visible_hikewne_sprite(ActorRecord *body, SpriteFrameState *sprite,
                                                     ActorRecord *actor)
{
    s16 sprite_direction = VIEW_DIRECTION(actor->creature.facing);

    /* Keep the current animation frame when the view direction changes. */
    if (body->sprite_direction != sprite_direction) {
        u8 *facing_frames = sprite->frameTable;

        set_sprite_group_frame(sprite, facing_frames[sprite_direction], sprite->frame_index);
        body->sprite_direction = sprite_direction;
    }
    if (dir_sprite_flag[sprite_direction] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
    } else {
        sprite->flags &= ~SPRITE_FLIP_X;
    }

    /* Tint for the first active status, also while paralysis stops the animation. */
    apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
    if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
        if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
            advance_sprite_animation_and_textures(sprite);
        }
        return;
    }

    /* Cancel hovering so the height update takes the landing path. */
    sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
    actor->creature.state_flags &= ~ACTOR_HOVERING;
}

static __inline__ void update_offscreen_hikewne_sprite(SpriteFrameState *sprite)
{
    /* Signal completion off screen unless the animation is paused. */
    if (sprite->flags & SPRITE_ANIM_PAUSED) {
        sprite->flags &= ~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
    } else {
        sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
    }
}

/* While Hikewne does not hover, move any remaining 16.16 bob into the offset and clear it. */
static __inline__ void fold_hikewne_bob(ActorRecord *body)
{
    body->height_offset.value -= body->action_work.height;
    body->action_count = 0;
    body->action_work.height = 0;
}

static __inline__ void resolve_hikewne_landing(ActorRecord *body, ObjectPosition *motion,
                                               ActorRecord *actor)
{
    s16 ground_delta;

    if (body->action_state_flags & ACTION_NO_GRAVITY) {
        return;
    }

    /* Test the moving position. Equality with the sampled height leaves ACTOR_GROUNDED clear. */
    ground_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                                 actor->creature.ground_height - HEIGHT_STEP) -
                   actor->creature.ground_height;
    if (ground_delta < body->height_offset.parts.high) {
        body->height_offset.parts.high = ground_delta;
        body->fall_ticks = 0;
        motion->velocity_z.v = 0;
        actor->creature.state_flags |= ACTOR_GROUNDED;
    }
}

static __inline__ void step_hikewne_idle(ActorRecord *body, SpriteFrameState *sprite,
                                         const ActorRecord *actor, enum HikewneIdleHalf half)
{
    enum { LAST_TICK_OF_FRAME = 1 };
    s32 bob_angle;

    /* The second animation continues the count from the first. */
    if (half == HIKEWNE_IDLE_FIRST && sprite->frame_index == 0 &&
        sprite->frame_ticks == LAST_TICK_OF_FRAME) {
        body->action_count = 0;
    }
    bob_angle = body->action_count++ * (ANGLE_FULL_TURN / HIKEWNE_BOB_TICKS);
    body->action_work.height = rsin(bob_angle) << HIKEWNE_BOB_SHIFT;

    /* Start the other half in the current view direction. */
    if (sprite->frame_index == HIKEWNE_SWITCH_FRAME && sprite->frame_ticks == LAST_TICK_OF_FRAME) {
        u8 *next_frames = half == HIKEWNE_IDLE_FIRST ? hikewne_alt_direction_frames : hikewne_direction_frames;

        SELECT_VIEW_FRAMES(sprite, next_frames, actor->creature.facing);
    }
}

static __inline__ void adjust_hikewne_hover(ActorRecord *body)
{
    s32 lower_edge = HOVER_HEIGHT;

    if (body->action_state_flags & ACTION_NO_GRAVITY) {
        return;
    }

    /* Up is negative. Leave the height unchanged between the two edges. */
    if (body->height_offset.parts.high > lower_edge) {
        body->height_offset.parts.high -= HOVER_STEP;
    } else if (body->height_offset.parts.high < lower_edge - HOVER_BAND) {
        body->height_offset.parts.high += HOVER_STEP;
    }
}

static __inline__ void update_hikewne_height(ActorRecord *body, ObjectPosition *motion,
                                             SpriteFrameState *sprite, ActorRecord *actor)
{
    actor->creature.state_flags &= ~ACTOR_GROUNDED;
    if (!(actor->creature.state_flags & ACTOR_HOVERING)) {
        fold_hikewne_bob(body);
        resolve_hikewne_landing(body, motion, actor);
        return;
    }

    /* An already updated sprite skips the bob but still gets a hover check. */
    if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
        if (sprite->frameTable == hikewne_direction_frames) {
            step_hikewne_idle(body, sprite, actor, HIKEWNE_IDLE_FIRST);
        } else if (sprite->frameTable == hikewne_alt_direction_frames) {
            step_hikewne_idle(body, sprite, actor, HIKEWNE_IDLE_SECOND);
        }
    }
    adjust_hikewne_hover(body);
}

static __inline__ void refresh_hikewne_ground(ActorRecord *body, const SpriteFrameState *sprite,
                                              ActorRecord *actor)
{
    s16 new_ground;

    if (!(actor->creature.state_flags & ACTOR_REFRESH_GROUND)) {
        return;
    }

    /* Change the reference floor at the tile centre without moving Hikewne in world Z. */
    actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
    new_ground = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                               tile_center(sprite->tile_y),
                                               actor->creature.ground_height - HEIGHT_STEP);
    if (new_ground < TERRAIN_NO_FLOOR) {
        body->height_offset.parts.high += actor->creature.ground_height - new_ground;
        actor->creature.ground_height = new_ground;
    }
}

/* While the actors choose, runs only the turn handler. Otherwise runs the callback, if one is set, and the state
 * handler, alternates the two bobbing idle animations and resolves ground contact. As in ActorActionHandler, one
 * record supplies both the action body and the actor whose turn count, status, facing and ground height the handlers
 * use. */
void update_entity_movement_and_ground(ActorRecord *body, ObjectPosition *motion,
                                                SpriteFrameState *sprite)
{
    ActorRecord *actor = body;

    /* During move selection run Hikewne's turn handler if it is installed. During another action only close
     * the choice: the queued path stays. */
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler handler = body->action_callback.handler;

        if (handler == update_hikewne_actor_behavior) {
            handler(body, motion, sprite, actor);
        } else {
            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }

    /* The lifecycle check can change the handler. The handler can select a new action. */
    {
        s16 previous_turn_updates = actor->creature.pending_turn_updates;

        if (refresh_actor_facing_and_lifecycle(body, motion, sprite, actor) != 0) {
            return;
        }
        if (body->action_callback.handler != 0) {
            body->action_callback.handler(body, motion, sprite, actor);
        }
        hikewne_behavior_handlers[body->action_id](body, motion, sprite, actor);

        if (previous_turn_updates != actor->creature.pending_turn_updates) {
            try_move_actor_to_valid_position(body, motion, sprite, actor);
        }
    }

    apply_hikewne_motion(body, motion, actor);

    /* The visible sprite update can cancel hovering before the height check. */
    /* BYTES: The height call stands in both branches because the original code has it twice. */
    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        update_visible_hikewne_sprite(body, sprite, actor);
        update_hikewne_height(body, motion, sprite, actor);
    } else {
        update_offscreen_hikewne_sprite(sprite);
        update_hikewne_height(body, motion, sprite, actor);
    }

    /* Refresh the floor if requested, then subtract the bob to get world Z. */
    refresh_hikewne_ground(body, sprite, actor);
    motion->z.w.i = actor->creature.ground_height + body->height_offset.parts.high -
                    body->action_work.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
