#include "common.h"
#include "town/person.h"
#include "town/person/position.h"

/* Starts ease_reaction_position_with_vertical_offset with a timer of 10. */
void start_reaction_ease_toward_anchor(TownObjectRecord *object) {
    object->handler = &ease_reaction_position_with_vertical_offset;
    object->timer = 0xA;
}
