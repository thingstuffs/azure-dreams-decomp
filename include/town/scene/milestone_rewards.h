#ifndef INCLUDE_TOWN_SCENE_MILESTONE_REWARDS_H
#define INCLUDE_TOWN_SCENE_MILESTONE_REWARDS_H

#include "common.h"
#include "shared/dungeon_item_entries.h"

/* Each counter selects three success flags and five possible responses. */
typedef struct MilestoneFlags {
    s16 ids[3];
} MilestoneFlags;

typedef struct MilestoneResponses {
    void *rewards[5];
} MilestoneResponses;

extern MilestoneFlags milestone_flag_ids[3];
extern MilestoneResponses milestone_response_table[3];

void *award_next_unearned_milestone(s32 counter_id);
s32 get_cycled_four_entry_value(void);
void *select_response_and_set_sbs32_flags(void);
void get_local_global_table(void);
extern void *scene_event_results[];
struct TownObjectSet;
char *select_response_selector_status_flags(struct TownObjectSet *entry, s32 entry_index, s32 selection);

extern s32 D_80017510;
extern char D_8001B8CC[];
extern char D_8001BFF8[];
extern char bar_okami_talk_fallback_message[];
extern char D_80021F90[];
extern char D_8002242C[];
extern char D_800224EE[];
extern char D_800225DB[];
extern char D_800225F5[];
extern char D_8002264A[];
extern s32 bar_milestone_award_levels[3];
extern u8 D_80020934[];
extern char D_80021386[];
extern char D_80021484[];
extern s32 town_map_gift_item_response;
extern s32 town_map_gift_unavailable_response;

extern DungeonItemEntry town_map_gift_item_descriptor;

#endif
