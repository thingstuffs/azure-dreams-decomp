/* Configure this callback using its own slot, table addresses and state constants. */
#include "common.h"
#include "m2c_compat.h"
#include "shared/town_object.h"

#include "town/person/object/object_entries_aliases.h"
#include "town/scene/event.h"
#include "town/data.h"
#include "town/person/object.h"

extern s32 primary_reaction_entries;



/*
 * Initializes entries from primary_reaction_entries, clears D_800826B8, and installs D_800CA0D4 with count ten
 * and angle 0x400.
 */
void init_mother_event_countdown(TownObjectRecord *object, struct ObjectPosition *unused_position, SpriteFrameState *init_data) {
    initialize_object_entries((object), init_data, &primary_reaction_entries);
    D_800826B8 = 0;
    object->handler = &D_800CA0D4;
    object->timer = 0xA;
    object->heading = 0x400;
}
