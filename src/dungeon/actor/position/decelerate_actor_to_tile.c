#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "dungeon/actor/position.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/direction.h"


/* Run an actor's hit recoil: apply the HP change and start defeat at zero HP, else slide it (only on screen), settle
 * it on its tile and end the recoil. */
void decelerate_actor_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        motion->velocity_x.v = (dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 15);
        motion->velocity_y.v = (dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 15);
        body->action_phase++;
        if (actor->creature.hp != 0) {
            if (sprite->flags & SPRITE_OFFSCREEN) {
                body->action_timer = 0;
                body->action_phase = ACTOR_RECOIL_SETTLE;
                return;
            }
            body->action_timer = 8;
        } else {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, 0);
            return;
        }
                /* fall through */
    case ACTOR_RECOIL_SLIDE:
    {
        s32 velocity_x;
        s32 velocity_y;
        u16 frames_left;

        velocity_x = motion->velocity_x.v;
        motion->velocity_x.v = velocity_x - (velocity_x / 4);
        velocity_y = motion->velocity_y.v;
        motion->velocity_y.v = velocity_y - (velocity_y / 4);
        frames_left = --body->action_timer;
        if ((s16)frames_left > 0) {
            return;
        }
        if (actor->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, 0);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;
    }

    case ACTOR_RECOIL_SETTLE:
    {
        s16 frames_left;

        frames_left = body->action_timer;
        if (frames_left != 0) {
            s32 origin_x;
            s32 origin_y;

            motion->velocity_x.v = ((tile_origin(sprite->tile_x) - (origin_x = motion->x.w.i - TILE_SIZE / 2)) << 15) / frames_left;
            origin_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v = ((tile_origin(sprite->tile_y) - origin_y) << 15) / body->action_timer;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        body->action_callback.handler = update_turn_and_hp_decay;
        body->action_id = ACTOR_STATE_NO_OP;
    }
    }

}
