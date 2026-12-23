#include "common.h"
#include "town/person/object.h"

#include "shared/town_object.h"

extern void **town_slot_10_animation_tables[];
extern PersonDescriptor town_slot_10_descriptor;
extern TownStateHandler town_slot_10_state_handlers[];
extern TownIndexedHandler town_slot_10_indexed_handlers[];

/*
 * Binds object fields 0x58/0x5C to town_slot_10_state_handlers/town_slot_10_indexed_handlers and fields 0x7C/0x80 to
 * town_slot_10_animation_tables/town_slot_10_descriptor.
 */
void set_person_descriptor_tables(TownObjectRecord *object) {
    object->state_handlers = town_slot_10_state_handlers;
    object->indexed_handlers = town_slot_10_indexed_handlers;
    object->animation_tables.lists = town_slot_10_animation_tables;
    object->descriptor = &town_slot_10_descriptor;
}
