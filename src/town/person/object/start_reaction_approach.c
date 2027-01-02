#include "common.h"
#include "shared/town_object.h"
#include "town/person/object.h"
#include "town/person.h"

/* Pass the object to start_reaction_ease_toward_anchor. */
void start_reaction_approach(TownObjectRecord *object) {
    start_reaction_ease_toward_anchor(object);
}
