#ifndef TOWN_SCENE_STATE_DATA_H
#define TOWN_SCENE_STATE_DATA_H

#include "common.h"

/* Bank 4CF800 selects the argument to scene service 0x230 with this halfword. */
extern s16 scene_selection_index;

/* Eight-byte charge record in the current scene's event-data table. */
typedef struct TownSceneChargeEntry {
    s32 charge;
    u8 pad_04[2];
    u8 row_index;
    u8 pad_07;
} TownSceneChargeEntry;

/* Current row in the 0x18-byte scene table, assigned by both lookup and charge selection. */
extern s32 selected_scene_row_index;

/* Current scene update state at 0x80019BB0. */
extern s32 scene_update_state;

/* Four-byte context passed to town scene entry dispatchers. */
extern s32 scene_state_dispatch_context;

/* Indexed progress entries reached through the town scene root's event_data. */
typedef struct TownEntryStatus {
    u8 pad_00[4];
    u8 state;
    u8 pad_05[3];
} TownEntryStatus;

typedef struct TownSceneCopiedState {
    u8 pad0[0x20];
    s32 unk20;
    u16 unk24;
    u16 unk26;
} TownSceneCopiedState;

TownSceneCopiedState *copy_indexed_entry_to_state(s32 entry_index);

struct TownObjectSet;
extern struct TownObjectSet *scene_saved_choice_row;
extern s32 scene_saved_choice_index;

/* The library scene names the middle halfword of its three dependency flag IDs here. */
extern s16 scene_request_flag_id;

extern u8 D_80019A6C[];
extern s32 D_80019A70[];
#endif
