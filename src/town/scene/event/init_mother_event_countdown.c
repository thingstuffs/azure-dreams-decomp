/* Configure this callback using its own slot, table addresses and state constants. */
#include "common.h"
#include "shared/town_object.h"

#include "town/person/object/object_entries_aliases.h"
#include "town/scene/event.h"
#include "town/data.h"
#include "town/person/object.h"

#include "town/person/action_heading_tables.h"
#include "town/person.h"
#include "shared/direction.h"



/*
 * Initializes entries from primary_reaction_entries, clears D_800826B8, and installs restore_heading_when_timer_ends with count ten
 * and angle 0x400.
 */
void init_mother_event_countdown(TownObjectRecord *object, struct ObjectPosition *unused_position, SpriteFrameState *sprite) {
    initialize_object_entries((object), sprite, primary_reaction_entries);
    D_800826B8 = 0;
    object->handler = restore_heading_when_timer_ends;
    object->timer = 0xA;
    object->heading = ANGLE_QUARTER_TURN;
}
