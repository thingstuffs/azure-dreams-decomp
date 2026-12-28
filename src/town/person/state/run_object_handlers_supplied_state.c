#include "common.h"
#include "town/menu/object.h"
#include "town/person/position.h"
#include "town/person/state.h"

/* Run both object handlers with the supplied state and context. */
void create_timed_effect_and_move_to_target(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    create_timed_effect_object(object, position, sprite);
    move_position_toward_target(object, position, sprite);
}
