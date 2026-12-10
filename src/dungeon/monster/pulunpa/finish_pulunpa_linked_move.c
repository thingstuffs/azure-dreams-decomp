#include "common.h"
#include "dungeon/actor.h"
#include "m2c_compat.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/pulunpa.h"

/* Selects the body's next action by its flag after both update checks succeed. */
void finish_pulunpa_linked_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *entity, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, motion, entity, actor) != 0) &&
        ((check_actor_floor_trap(entity, actor) << 0x10) > 0)) {
        if (body->unk_A4.bytes[3] != 0) {
            body->unk_8C.address = pulunpa_variant_action_address;
        } else {
            body->unk_8C.address = pulunpa_action_resume_address;
        }
    }
}
