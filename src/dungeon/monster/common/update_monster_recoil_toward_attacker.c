#include "shared/actor_status_flags.h"
#include "dungeon/monster/hikewne.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"

/* The monster takes a hit: applies the HP change, makes it slide and returns it to its tile, or starts its defeat at
 * zero HP. */
void update_monster_recoil_toward_attacker(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                           ActorRecord *actor) {
    s16 timer;
    ObjectNodeHeader *owner_node;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v =
            -dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 15;
        position->velocity_y.v =
            -dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 15;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, hikewne_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        timer = RECOIL_WAIT_FOR_ANIMATION;
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = timer;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        position->velocity_x.v -= position->velocity_x.v / 4;
        position->velocity_y.v -= position->velocity_y.v / 4;

        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }

        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, hikewne_defeat_direction_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        timer = body->action_timer;
        if (timer != 0) {
            s32 tile_coord;
            s32 offset_coord;

            tile_coord = sprite->tile_x << TILE_SHIFT;
            offset_coord = position->x.w.i;
            offset_coord -= TILE_SIZE / 2;
            position->velocity_x.v = ((tile_coord - offset_coord) << 15) / timer;

            offset_coord = position->y.w.i;
            offset_coord -= TILE_SIZE / 2;
            tile_coord = sprite->tile_y << TILE_SHIFT;
            position->velocity_y.v =
                ((tile_coord - offset_coord) << 15) / body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x,
                                       sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_hikewne_turn;
        return;

    default:
        return;
    }
}
