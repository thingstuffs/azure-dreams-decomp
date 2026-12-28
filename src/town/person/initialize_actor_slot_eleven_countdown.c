#include "common.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"

#include "town/data.h"


/* Initializes entries from timed_reaction_entries, clears D_800826B8, and installs spin_actor_then_restore_heading with count four. */
void begin_timed_reaction(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, timed_reaction_entries);
    D_800826B8 = 0;
    actor->handler = spin_actor_then_restore_heading;
    actor->timer = 4;
}
