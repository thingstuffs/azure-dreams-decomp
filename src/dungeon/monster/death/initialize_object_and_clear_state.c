
#include "common.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/death.h"

/* Initialize the object, save its A4 value, and clear its trailing state. */
void initialize_object_and_clear_state(ActorRecord *object, ObjectPosition *position, SpriteFrameState *init_context, ActorRecord *actor) {
    s32 saved_a4;

    update_actor_hop_and_shrink(object, position, init_context, actor);
    saved_a4 = object->unk_A4.value;
    object->unk_A4.halves.high.s = 0;
    object->unk_AC.value = 0;
    object->unk_B0.value = 0;
    /* BYTES: Splitting the saved scratch word changes the store. */
    *(s32 *)&object->unk_A8 = saved_a4;
}
