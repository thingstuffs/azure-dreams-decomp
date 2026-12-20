#ifndef TOWN_PERSON_ACTOR_DATA_REFERENCES_G00663_H
#define TOWN_PERSON_ACTOR_DATA_REFERENCES_G00663_H
/* Actor data references. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/engine:800D58B8. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"

/* The animation and heading slots both point to lists of words. */
extern s32 person_replacement_animation_entries[];
extern s32 person_replacement_descriptor_entries[];
extern s32 person_linked_variant_animation_entries[];
extern s32 person_linked_field_descriptor_entries[];
extern s32 D_800D6244[];
extern s32 D_800D62C4[];
extern s32 person_initial_animation_entries[];
extern s32 person_initial_descriptor_entries[];
extern s32 person_default_animation_entries[];
extern s32 person_record_descriptor_entries[];
extern s32 person_linked_object_descriptor_entries[];
extern s32 owner_followed_heading_entries[];

struct SpriteFrameState;

/* Functions defined in this translation unit. */
void set_linked_data_pointers_variant_1(TownObjectRecord *record, ObjectPosition *unused_context, struct SpriteFrameState *unused_sprite);
void set_linked_data_pointers_variant_2(TownObjectRecord *object);
void set_linked_data_field_pointer(TownObjectRecord *object);

#endif
