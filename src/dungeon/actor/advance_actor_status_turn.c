#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/motion.h"


/* Processes the actor's pending turns, takes 1 HP when they are used up and starts its defeat at 0 HP, else any
 * pending HP change. */
void update_turn_and_hp_decay(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 previous_turn_updates;

    if (actor->creature.pending_turn_updates > 0) {
        previous_turn_updates = (s8)((u8)actor->creature.pending_turn_updates + 0);
        actor->creature.target = 0;
        update_actor_status_and_mp(actor);
        if (previous_turn_updates != 0 && actor->creature.pending_turn_updates == 0) {
            actor->creature.hp--;
        }
        if (actor->creature.hp == 0) {
            g_dungeon_status.pending_display_owner = NODE_HEADER(actor);
            begin_actor_defeat_with_frames(body, position, sprite, 0);
            return;
        }
    }
    if (actor->creature.hp_delta != 0) {
        apply_healing_or_begin_recoil(body, position, sprite, 0);
    }
}
