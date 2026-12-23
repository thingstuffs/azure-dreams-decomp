#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/motion.h"


/* Processes active status, counts completed transitions, and dispatches follow-up work. */
void advance_actor_status_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 previous_status;

    if (actor->pending_turn_updates > 0) {
        previous_status = (s8)((u8)actor->pending_turn_updates + 0);
        actor->target = 0;
        update_actor_status_and_mp(actor);
        if (previous_status != 0 && actor->pending_turn_updates == 0) {
            actor->hp--;
        }
        if (actor->hp == 0) {
            g_dungeon_status.pending_display_owner = NODE_HEADER(actor);
            begin_actor_display_action(body, position, sprite, 0);
            return;
        }
    }
    if (actor->hp_delta != 0) {
        begin_ready_actor_directional_action(body, position, sprite, 0);
    }
}
