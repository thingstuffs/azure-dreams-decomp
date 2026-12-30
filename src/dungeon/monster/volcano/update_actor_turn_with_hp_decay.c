#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Runs an actor's turn without moves of its own: a push or its pending turns (1 HP when they run out), then defeat or
 * a pending HP change. */
void update_volcano_rock_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    s16 previous_turn_updates;

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        if (body->action_id != ACTOR_STATE_NO_OP) {
            body->action_id = ACTOR_STATE_NO_OP;
        }
    }
    if (actor->creature.pending_turn_updates > 0) {
        previous_turn_updates = (s8)((u8)actor->creature.pending_turn_updates + 0);
        actor->creature.target = NULL;
        update_actor_status_and_mp(actor);
        if ((previous_turn_updates != 0) && (actor->creature.pending_turn_updates == 0)) {
            actor->creature.hp -= 1;
        }
        if (actor->creature.hp == 0) {
            g_dungeon_status.pending_display_owner = NODE_HEADER(actor);
            begin_actor_defeat_with_frames(body, position, sprite, NULL);
            return;
        }
    }
    if (actor->creature.hp_delta != 0) {
        apply_healing_or_begin_recoil(body, position, sprite, NULL);
    }
}
