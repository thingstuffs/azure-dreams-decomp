#include "common.h"
#include "shared/town_object.h"
#include "shared/object_index_slots.h"

#include "town/person.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "town/person/animation_list_and_descriptor_switches.h"
#include "town/data.h"
/* Makes mia_sparkling_glasses_animation_entries the person's animations, clears its slot's motion ID and applies the
 * setup. */
void replace_object_entry_and_apply_setup(TownObjectRecord *object, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    object->descriptor->entries[1] = mia_sparkling_glasses_animation_entries;
    object_index_slots[object->slot].motion_id = 0;
    reset_person_animation_and_script_handler(object, position, sprite);
}
