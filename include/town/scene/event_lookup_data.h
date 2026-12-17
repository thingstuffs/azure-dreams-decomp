#ifndef TOWN_SCENE_EVENT_LOOKUP_DATA_H
#define TOWN_SCENE_EVENT_LOOKUP_DATA_H

#include "common.h"
#include "town/scene/position_entry.h"

/* Shared 16-byte context passed to town scene entry lookups. */
extern u8 scene_event_lookup_context[16];

extern u8 D_800178F8[8];
extern u8 D_800178FC[8];
extern u8 D_80017918[8];
extern s32 D_80017F94[];
extern s32 D_80017FB4[];
extern void *D_80018034[];
extern u8 D_800189FC[16];
extern s32 D_800196F4[];
extern u8 D_8001ABA0[16];
extern u8 D_8001B333[];
extern u8 D_8001B3D2[];
extern u8 D_8001E6F8[];
extern u8 D_8001F4CD[];
extern u8 D_8001F4E2[];
extern u8 D_80020F85[];
extern u8 D_80020FC7[];
extern u8 D_80022E7E[];
extern u8 D_800188AC[];
extern u8 D_800189CC[16];

extern ScenePositionEntry nico_house_event_position_entries[2];
extern ScenePositionEntry scene_override_fallback_response_entries;
extern ScenePositionEntry cherrl_house_oyako_genka_response_entries;

#endif
