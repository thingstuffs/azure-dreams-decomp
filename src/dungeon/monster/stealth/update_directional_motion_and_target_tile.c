#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"

#include "dungeon/monster/stealth.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Stealth takes a hit: applies the HP change, makes it slide and returns it to its tile, or starts its defeat at
 * zero HP. */
void update_stealth_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity)
{
    s16 return_timer;
    s16 initial_timer;
    s32 velocity_y;
    s32 direction;
    s32 velocity_x;
    s32 target_x;
    s32 origin_x;
    s32 target_y;
    s32 origin_y;
    u8 state;

    state = body->action_phase;
    direction = FACING_DIRECTION(entity->creature.movement_facing);

    switch (state) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(entity);
        motion->velocity_x.v =
            dir_step_x[direction] << 16;
        motion->velocity_y.v =
            dir_step_y[direction] << 16;
        body->action_phase++;

        if (entity->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, stealth_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }

        initial_timer = RECOIL_WAIT_FOR_ANIMATION;
        if (entity->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            initial_timer = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = initial_timer;

        velocity_x = motion->velocity_x.v;
        motion->velocity_x.v = velocity_x - (velocity_x / 4);

        velocity_y = motion->velocity_y.v;
        motion->velocity_y.v = velocity_y - (velocity_y / 4);

    /* fallthrough */
    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -=
            dir_step_x[direction] << 13;
        motion->velocity_y.v -=
            dir_step_y[direction] << 13;

        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }

        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (entity->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, stealth_defeat_direction_frames);
        } else {
            body->action_timer = 8;
            body->action_phase++;
        }
        return;

    case ACTOR_RECOIL_SETTLE:
        return_timer = body->action_timer;
        if (return_timer != 0) {
            target_x = tile_origin(sprite->tile_x);
            origin_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v =
                ((target_x - origin_x) << 15) / return_timer;
            target_y = tile_origin(sprite->tile_y);
            origin_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v =
                ((target_y - origin_y) << 15) /
                body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        body->action_callback.handler = dispatch_monster_actions_with_special;

        return;
    default:
        return;
    }
}
