
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/hikewne.h"

/* Run the shared hop and shrink update, then clear action_work.parts.high, a stored height offset. */
void update_hovering_monster_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
    body->action_work.parts.high = 0;
}
