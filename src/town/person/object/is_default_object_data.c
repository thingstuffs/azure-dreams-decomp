#include "common.h"
#include "shared/town_object.h"
#include "town/person/object.h"
#include "town/person/animation_list_and_descriptor_switches.h"

/* Returns whether the person's first animation list is person_default_animation_entries. */
s32 is_default_object_data(TownObjectRecord *object) {
    return *object->animation_tables.lists == person_default_animation_entries;
}
