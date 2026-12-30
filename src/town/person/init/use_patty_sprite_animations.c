#include "town/person.h"
#include "town/person/object.h"
#include "town/person/animation_list_and_descriptor_switches.h"

/* Gives the person its initial animation list and initial entry 1 of its descriptor. */
void use_patty_sprite_animations(TownObjectRecord *object, ObjectPosition *unused_position,
                                 struct SpriteFrameState *unused_sprite) {
    *object->animation_tables.lists = person_initial_animation_entries;
    object->descriptor->entries[1] = person_initial_descriptor_entries;
}
