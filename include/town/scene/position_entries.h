#ifndef TOWN_SCENE_POSITION_ENTRIES_H
#define TOWN_SCENE_POSITION_ENTRIES_H

#include "common.h"
#include "town/scene/motion.h"

struct TownObjectSet;

typedef struct ScenePositionEntry {
    s16 id;
    s16 selector;
    s32 result;
} ScenePositionEntry;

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

long resolve_entry_with_override_49(struct TownObjectSet *context, s32 unused, s32 selection);

/* Placed entry points for apply_entry_position. */
s32 func_80018044(ScenePositionEntry *entries, void *object, void *context, s32 selection);
s32 func_800181C8(ScenePositionEntry *entries, void *object, void *context, s32 selection);
s32 func_800182E4(ScenePositionEntry *entries, void *object, void *context, s32 selection);

extern ScenePositionTemplate flag_20_choice_position_template;

extern s16 flag_20_choice_position_flags[];

extern u8 D_80017580[];
extern u8 D_8001759C[];
extern u8 D_8001768C[];
extern u8 D_800179CC[];
extern u8 D_80017A2F[];
extern char D_80017AB4[];
extern char D_80018042[];
extern char D_800182CA[];
extern u8 D_80018481[];
extern char D_8001857B[];
extern u8 D_80018642[];
extern char D_80018898[];
extern u8 D_80018B70[];
extern u8 D_80018D54[];
extern u8 D_80018F15[];
extern u8 D_800190C3[];
extern u8 D_8001A41C[];
extern s16 D_80017850[];
extern u8 D_80017FA8[];
extern u8 D_80018980[];
extern s32 *D_80018BA4;
extern u8 D_80018ED1[9];
extern ScenePositionEntry D_8001770C[];
extern ScenePositionEntry D_80017ED4[];
extern ScenePositionEntry D_80017EDC[];
extern ScenePositionEntry D_80017EE4[];
extern ScenePositionEntry D_80018D78[];
extern ScenePositionEntry hospital_cherrl_trigger_clear_position;
extern ScenePositionEntry hospital_cherrl_trigger_set_position;

#endif
