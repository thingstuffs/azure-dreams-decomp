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

void *get_bar_milestone_reward(s32 counter_id);
s32 get_cycled_four_entry_value(void);
void *select_response_and_set_sbs32_flags(void);
void request_home_bath_rescan(void);
extern void *scene_event_results[];
struct SceneObjectSet;
char *select_bar_text_by_person_and_flag_casino(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id);

extern char bar_okami_talk_fallback_message[];
extern char bar_pad14_clear_selector_18_message[];
extern char bar_pad35_high_y_message[];
extern char bar_pad35_low_y_message[];
extern char bar_pad14_set_selector_18_message[];
extern char bar_pad14_set_selector_19_message[];
extern char bar_pad14_set_selector_12_message[];
extern s32 bar_milestone_award_levels[3];
extern u8 bar_pad25_message[];
extern char bar_selector_18_message[];
extern char bar_pad09_message[];
extern s32 town_map_gift_item_response;
extern s32 town_map_gift_unavailable_response;

extern DungeonItemEntry town_map_gift_item_descriptor;

extern char bar_selector_12_pad11_message[];

extern char bar_selector_12_pad12_message[];

#endif
