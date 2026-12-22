#ifndef TOWN_SCENE_POSITION_ENTRIES_H
#define TOWN_SCENE_POSITION_ENTRIES_H

#include "common.h"
#include "town/scene/motion.h"

struct TownObjectSet;

#include "town/scene/position_entry.h"

typedef struct ScenePositionTemplate {
    ScenePositionEntry rows[5];
} ScenePositionTemplate;

/* Zero-terminated list of flags that must all be set before apply_entry_position sets the context flag. */
extern s16 scene_dispatch_context[];

extern ScenePositionEntry sbs18_choice_position_entries[];
extern s16 sbs18_choice_position_flags[];

extern ScenePositionEntry first_choice_action_position_entries[];
extern s16 first_choice_action_position_flags[];

extern ScenePositionEntry sbs17_choice_position_entries[];
extern s16 sbs17_choice_position_flags[];

void *lookup_entry_value(struct TownObjectSet *unused_0, s32 unused_1, s32 lookup_key);
void *resolve_entry_with_override_49(struct TownObjectSet *context, s32 unused, s32 selection);

/* Placed entry points for apply_entry_position. */
s32 func_80018044(ScenePositionEntry *entries, void *object, void *context, s32 selection);
s32 func_800181C8(ScenePositionEntry *entries, void *object, void *context, s32 selection);
s32 func_800182E4(ScenePositionEntry *entries, void *object, void *context, s32 selection);

extern ScenePositionTemplate flag_20_choice_position_template;

extern s16 flag_20_choice_position_flags[];

extern u8 casino_room_selection_49_override_response[];
extern char gym_selection_45_override_response[];
extern char gym_selection_69_override_response[];
extern u8 casino_selection_50_override_response[];
extern char gym_selection_52_override_response[];
extern u8 casino_selection_33_override_response[];
extern char gym_selection_41_42_override_response[];
extern u8 casino_selection_12_pad14_response[];
extern u8 monster_shop_count_zero_54_response[];
extern u8 monster_shop_count_zero_entry_38_response[];
extern u8 sbs17_choice_first_value_12_override_response[9];
extern ScenePositionEntry hospital_cherrl_trigger_clear_position;
extern ScenePositionEntry hospital_cherrl_trigger_set_position;

#endif
