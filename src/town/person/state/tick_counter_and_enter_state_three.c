#include "common.h"

#include "shared/town_object.h"
#include "town/person/state.h"
typedef struct ReactionState ReactionState;

#include "town/person/object_setup.h"
#include "town/person/object.h"
/* If select_object_setup_path returns zero, count down. On expiry set work_90 to 3 and start the reaction jump. */
void tick_counter_and_enter_state_three(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite,
                                        s32 unused_arg) {
    if (select_object_setup_path(object, position, sprite) == 0) {
        object->timer--;
        if (object->timer <= 0) {
            object->work_90 = 3;
            start_actor_reaction_jump(object, position, sprite);
        }
    }
}
