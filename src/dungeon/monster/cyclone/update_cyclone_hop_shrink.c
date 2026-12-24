
struct SpriteFrameState;
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/cyclone.h"
#include "dungeon/actor.h"



/* Calls update_actor_hop_and_shrink on the record, then clears unk_A6. */
void update_hovering_monster_recall_with_bob_in_action_data(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, motion, sprite, actor);
    body->action_data.halves.high = 0;
}
