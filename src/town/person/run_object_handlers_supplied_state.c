#include "common.h"
#include "town/person.h"
#include "town/person/object.h"
#include "town/person/state.h"

/* Start the person's target move, then install create_timed_effect_and_move_to_target as the handler. */
void start_target_move_with_timed_effect(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    init_person_target_move(object, position, sprite);
    object->handler = &create_timed_effect_and_move_to_target;
}
