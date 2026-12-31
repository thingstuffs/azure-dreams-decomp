/* Puts the event cycle back to its start (object sets, index and script flags) and rolls the SBS35 flags. */
#ifndef TOWN_SCENE_GRANDPA_HOUSE_EVENT_CYCLE_AND_RANDOM_FLAGS_H
#define TOWN_SCENE_GRANDPA_HOUSE_EVENT_CYCLE_AND_RANDOM_FLAGS_H

#include "common.h"
#include "script_symbols.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/object.h"

extern u16 town_event_cycle_index;
extern SceneObjectSet *event_cycle_active_object_sets;

void reset_event_cycle_and_roll_sbs35_flags(void);

#endif
