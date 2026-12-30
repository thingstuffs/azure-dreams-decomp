#include "common.h"
#include "town/person.h"
#include "town/person/position.h"

/* Starts easing the person back to its origin, with a timer of 10. */
void start_reaction_ease_to_target(TownObjectRecord *object, ObjectPosition *unused_position,
                                   SpriteFrameState *unused_sprite, struct GameWork *unused_game) {
    object->handler = &ease_reaction_position_to_target;
    object->timer = 10;
}
