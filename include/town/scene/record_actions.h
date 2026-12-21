#ifndef TOWN_SCENE_RECORD_ACTIONS_H
#define TOWN_SCENE_RECORD_ACTIONS_H

#include "common.h"
struct TownObjectSet;

void *func_8001793C(struct TownObjectSet *entry, s32 entry_index, s32 context);
s32 check_record_flag_if_unblocked(const struct TownObjectSet *record);
s32 find_first_eligible_entry(struct TownObjectSet *set, s32 unused_group_bits);

/* Placed entry points for apply_selected_entry_values. */
s32 func_800173CC(struct TownObjectSet *record, s32 entry_index);
s32 func_8001991C(struct TownObjectSet *record, s32 entry_index);
s32 func_80017D80(struct TownObjectSet *record, s32 entry_index);

s32 func_800176B8(struct TownObjectSet *record, s32 entry_index);
s32 func_80018504(struct TownObjectSet *record, s32 entry_index);

s32 apply_entry_values_and_set_nico_love(struct TownObjectSet *record, s32 entry_index);
s32 process_context_entry_with_fallback(struct TownObjectSet *record, s32 entry_index);
s32 apply_selected_entry_values_for_mascot1(struct TownObjectSet *entry, s32 entry_index);
s32 set_entry_flag_if_s24_door_open(struct TownObjectSet *record, s32 entry_index);

struct TownSpawnEntry;
struct TownSpawnEntry *populate_records_and_normalize_kind(void);

extern u8 D_8001ADE7[16];
extern u8 D_8001AE39[16];
extern u8 D_8001E240[];
extern u8 D_8001E27C[];
extern u8 D_8001E2E0[];
extern u8 library_first_entry_response[16];
extern u8 D_8001E6B4[];
extern u8 D_8001D6B0[];
extern u8 D_8001D7A0[];
#endif
