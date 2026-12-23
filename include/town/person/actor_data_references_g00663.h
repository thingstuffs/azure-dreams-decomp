#ifndef TOWN_PERSON_ACTOR_DATA_REFERENCES_G00663_H
#define TOWN_PERSON_ACTOR_DATA_REFERENCES_G00663_H
/* Actor data references. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"

/* The animation and heading slots both point to lists of words. */
extern void *person_replacement_animation_entries[];
extern void *person_replacement_descriptor_entries[];
extern void *person_linked_variant_animation_entries[];
extern void *person_linked_field_descriptor_entries[];
extern void *person_initial_animation_entries[];
extern void *person_initial_descriptor_entries[];
extern void *person_default_animation_entries[];
extern void *person_record_descriptor_entries[];
extern void *person_linked_object_descriptor_entries[];
extern void *owner_followed_heading_entries[];

struct SpriteFrameState;

/* Functions defined in this file. */
void set_linked_data_pointers_variant_1(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void set_linked_data_pointers_variant_2(TownObjectRecord *object);
void set_linked_data_field_pointer(TownObjectRecord *object);

#endif
