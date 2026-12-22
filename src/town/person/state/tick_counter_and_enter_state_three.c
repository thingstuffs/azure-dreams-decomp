#include "common.h"

#include "shared/town_object.h"
#include "town/person/state.h"
typedef struct ReactionState ReactionState;



#include "town/person/object_setup.h"
#include "town/person/object.h"
/* Decrement the counter when the check returns zero and enter state 3 when it expires. */
void tick_counter_and_enter_state_three(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite, s32 check_arg) {
    if (select_object_setup_path(object, position, sprite) == 0) {
        object->timer--;
        if ((s16)object->timer <= 0) {
            object->unk_90 = 3;
            initialize_actor_reaction_and_fixed_state(object, position, sprite);
        }
    }
}
