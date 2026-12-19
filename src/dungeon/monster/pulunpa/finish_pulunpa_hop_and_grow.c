#include "common.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/actor.h"



/* Selects an action from the variant flag when the condition is met. */
void finish_pulunpa_hop_and_grow(ActorRecord *object, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *extra)
{
    ActorActionHandler selected_action;

    if (update_actor_hop_and_grow(object, motion, sprite, extra) != 0) {
        if (object->unk_A4.bytes[3] != 0) {
            selected_action = pulunpa_variant_action_address;
        } else {
            selected_action = pulunpa_action_resume_address;
        }
        object->unk_8C.handler = selected_action;
    }
}
