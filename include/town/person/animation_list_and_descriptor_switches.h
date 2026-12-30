#ifndef TOWN_PERSON_ANIMATION_LIST_AND_DESCRIPTOR_SWITCHES_H
#define TOWN_PERSON_ANIMATION_LIST_AND_DESCRIPTOR_SWITCHES_H
/* Actor data references. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"

/* The animation and heading slots both point to lists of words. */
extern TownAnimationSource person_replacement_animation_entries[];
extern TownAnimationSource person_replacement_descriptor_entries[];
extern TownAnimationSource fur_sweeping_animation_entries[];
extern TownAnimationSource person_linked_field_descriptor_entries[];
extern TownAnimationSource person_initial_animation_entries[];
extern TownAnimationSource person_initial_descriptor_entries[];
extern TownAnimationSource person_default_animation_entries[];
extern TownAnimationSource person_record_descriptor_entries[];
extern TownAnimationSource person_linked_object_descriptor_entries[];
extern TownAnimationSource owner_followed_heading_entries[];

struct SpriteFrameState;

void use_followed_sprite_animations(TownObjectRecord *object, ObjectPosition *unused_position,
                                    struct SpriteFrameState *unused_sprite);
void set_linked_data_pointers_variant_2(TownObjectRecord *object);
void set_linked_data_field_pointer(TownObjectRecord *object);

#endif
