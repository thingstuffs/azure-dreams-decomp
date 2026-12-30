#include "dungeon/monster/u_boat.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

/* Starts U-Boat's attack once the action slot is free. A submerged U-Boat surfaces first. */
void begin_u_boat_attack_or_surface(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    if (body->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) {
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
            apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES,
                                                  CAMERA_FOLLOW_DEPTH);
            if (try_claim_dungeon_action_slot(actor) == 0) {
                body->action_callback.handler = NULL;
                body->action_id = ACTOR_STATE_ATTACK;
                body->action_phase = 0;
                body->action_timer = 0;
                actor->creature.pending_turn_updates--;
                body->action_state_flags |= ACTION_NO_GRAVITY;
                prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
                actor->creature.accuracy = ACCURACY_NORMAL;
                actor->creature.attack_bonus = 0;
                return;
            }
        }
    } else {
        begin_u_boat_surface(body, position, sprite, 1, U_BOAT_SURFACE_FOR_ORDER);
    }
}
