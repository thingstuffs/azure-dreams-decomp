#ifndef TOWN_SCENE_EVENT_LOOKUP_DATA_H
#define TOWN_SCENE_EVENT_LOOKUP_DATA_H

#include "common.h"
#include "town/scene/position_entry.h"

/* Shared 16-byte context passed to town scene entry lookups. */
extern s16 scene_event_lookup_context[8];

extern ScenePositionEntry nico_house_low_id_override_entries[2];
extern u8 nico_house_low_id_entry_11_override_response[16];
extern u8 nico_house_gated_cycle_override_response[];
extern u8 nico_house_event_1_response[];
extern u8 home_entry_4_three_enabled_response[];
extern u8 home_entry_4_default_event_response[];
extern u8 home_mode_one_event_response[];
extern u8 carpenter_fixed_response[];

extern ScenePositionEntry nico_house_event_position_entries[2];
extern ScenePositionEntry scene_override_fallback_response_entries;
extern s32 scene_override_fallback_response;
extern ScenePositionEntry cherrl_house_oyako_genka_response_entries;

#endif
