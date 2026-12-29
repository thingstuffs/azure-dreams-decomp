#ifndef TOWN_PERSON_EFFECTS_H
#define TOWN_PERSON_EFFECTS_H

#include "common.h"
#include "shared/town_object.h"

struct ObjectPosition;
void spawn_person_radial_effects(struct ObjectPosition *origin);

extern TownAnimationSource timeout_effect_heading_entries[];
extern TownAnimationSource selfi_magic_fade_heading_entries[];
void spawn_person_offset_effect(struct ObjectPosition *radial_source, s16 angle);

#endif
