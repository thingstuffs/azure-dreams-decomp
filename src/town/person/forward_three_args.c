#include "common.h"
#include "town/person.h"

/* Forward the three values to set_mia_initial_entries_and_apply_setup. */
void forward_three_args(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    set_mia_initial_entries_and_apply_setup(object, position, sprite);
}
