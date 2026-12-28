#include "common.h"
#include "shared/town_object.h"
#include "town/person/object.h"
#include "town/person.h"

/* Pass the object to start_reaction_ease_toward_anchor. */
void update_reaction_vertical_ease(TownObjectRecord *object) {
    start_reaction_ease_toward_anchor(object);
}
