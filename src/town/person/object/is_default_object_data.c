#include "common.h"
#include "shared/town_object.h"
#include "town/person/object.h"
#include "town/person/actor_data_references_g00663.h"

/* Checks whether the object's referenced value is the address of D_800D68E8. */
s32 is_default_object_data(TownObjectRecord *object) {
    return *object->animation_tables.as_pps32 == person_default_animation_entries;
}
