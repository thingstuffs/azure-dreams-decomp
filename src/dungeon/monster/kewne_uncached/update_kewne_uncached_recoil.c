#include "shared/object_node.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kewne_uncached.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Applies the pending HP change to Kewne, never leaving it at 0 HP, then plays the recoil and settles Kewne on its
 * tile. */
void update_kewne_uncached_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor) {
    s16 ticks_left;
    s32 min_hp;
    s32 state;

    state = body->action_phase;
    min_hp = 1;
    switch (state) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        body->action_phase++;
        if (actor->creature.hp == 0) {
            actor->creature.hp = min_hp;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        position->velocity_x.v = (-(dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)])) << 15;
        position->velocity_y.v = (-(dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)])) << 15;
        body->action_timer = 8;
    /* fallthrough */
    case ACTOR_RECOIL_SLIDE:
        position->velocity_x.v += (dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)]) << 10;
        position->velocity_y.v += (dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)]) << 10;
        body->action_timer--;
        if (body->action_timer <= 0) {
            if (actor->creature.hp == 0) {
                actor->creature.hp = 1;
            }
            body->action_timer = 8;
            body->action_phase++;
            return;
        }
        return;
    case ACTOR_RECOIL_SETTLE:
        ticks_left = body->action_timer;
        if (ticks_left != 0) {
            position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 15) / ticks_left;
            position->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 15) / body->action_timer;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
                g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
                body->action_callback.handler = update_kewne_uncached_turn;
            } else {
                body->action_callback.handler = update_kewne_uncached_turn;
            }
        }
        return;
    default:
        return;
    }
}
