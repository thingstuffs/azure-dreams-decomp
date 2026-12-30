
struct SpriteFrameState;
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/cyclone.h"
#include "dungeon/actor.h"

/* Runs the shared hop and shrink update, then clears action_data.halves.high. */
void update_hovering_monster_recall_with_bob_in_action_data(ActorRecord *body, ObjectPosition *position,
                                                            SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
    body->action_data.halves.high = 0;
}
