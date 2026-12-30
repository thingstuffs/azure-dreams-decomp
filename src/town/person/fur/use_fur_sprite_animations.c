#include "common.h"
#include "town/person/animation_list_and_descriptor_switches.h"
#include "shared/town_object.h"
#include "town/person/object.h"

/* Gives the person the replacement animation list and the replacement entry 1 of its descriptor. */
void use_fur_sprite_animations(TownObjectRecord *object, ObjectPosition *unused_position,
                               struct SpriteFrameState *unused_sprite) {
    *object->animation_tables.lists = person_replacement_animation_entries;
    object->descriptor->entries[1] = person_replacement_descriptor_entries;
}
