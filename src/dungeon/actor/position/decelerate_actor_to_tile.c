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
 * it on its tile and end the recoil. The turn callback that takes over is that of the walls; the place of the volcano
 * rock takes the callback of the rock. */
void update_wall_or_rock_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v = (dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 15);
        position->velocity_y.v = (dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 15);
        body->action_phase++;
        if (actor->creature.hp != 0) {
            if (sprite->flags & SPRITE_OFFSCREEN) {
                body->action_timer = 0;
                body->action_phase = ACTOR_RECOIL_SETTLE;
                return;
            }
            body->action_timer = 8;
        } else {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, NULL);
            return;
        }
                /* fall through */
    case ACTOR_RECOIL_SLIDE: {
        s32 velocity_x;
        s32 velocity_y;
        u16 frames_left;

        velocity_x = position->velocity_x.v;
        position->velocity_x.v = velocity_x - (velocity_x / 4);
        velocity_y = position->velocity_y.v;
        position->velocity_y.v = velocity_y - (velocity_y / 4);
        frames_left = --body->action_timer;
        if ((s16)frames_left > 0) {
            return;
        }
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, NULL);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;
    }

    case ACTOR_RECOIL_SETTLE: {
        s16 frames_left;

        frames_left = body->action_timer;
        if (frames_left != 0) {
            s32 origin_x;
            s32 origin_y;

            position->velocity_x.v =
                ((tile_origin(sprite->tile_x) - (origin_x = position->x.w.i - TILE_SIZE / 2)) << 15) / frames_left;
            origin_y = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v = ((tile_origin(sprite->tile_y) - origin_y) << 15) / body->action_timer;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        body->action_callback.handler = update_wall_turn;
        body->action_id = ACTOR_STATE_NO_OP;
    }
    }
}
