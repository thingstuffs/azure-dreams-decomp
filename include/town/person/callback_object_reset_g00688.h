#ifndef TOWN_PERSON_CALLBACK_OBJECT_RESET_G00688_H
#define TOWN_PERSON_CALLBACK_OBJECT_RESET_G00688_H
struct ObjectPosition;
struct TownObjectRecord;
/* Reset the person's motion and brighten the sprite, optionally starting a particle burst first. */

#include "common.h"
#include "shared/town_object.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "shared/object_index_slots.h"


#include "town/map/object.h"
#include "town/person/object_setup.h"
extern TownAnimationSource brighten_object_heading_entries[];

void create_object_and_brighten(struct TownObjectRecord *object, struct ObjectPosition *position, SpriteFrameState *sprite);
void reset_object_entry_and_brighten(struct TownObjectRecord *object, struct ObjectPosition *position, SpriteFrameState *sprite);

#endif
