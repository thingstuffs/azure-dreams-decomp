#ifndef TOWN_SCENE_STATE_DATA_H
#define TOWN_SCENE_STATE_DATA_H

#include "common.h"
#include "town/map/variant_data.h"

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

/* One 0x18-byte row of the town scene table; selected_scene_row_index picks the current row and the scene
 * readers return its words, its halfword or index the lookup values by its byte. */
typedef struct SceneRow {
    /* 0x00 */ s32 cue; /* returned by get_cue_table_entry the first time the row's cue flag is set */
    /* 0x04 */ s32 unk_04;
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s32 unk_10;
    /* 0x14 */ s16 unk_14; /* compared with 0x5C; copied into the player position destination */
    /* 0x16 */ u8 lookup_index; /* index into the scene lookup values; tested against 2 */
    /* 0x17 */ u8 pad_17;
} SceneRow;

extern SceneRow scene_rows[];

/* Current scene update state at 0x80019BB0. */
extern s32 scene_update_state;

/* Four-byte context passed to town scene entry dispatchers. */
extern s32 scene_state_dispatch_context;

/* Indexed progress entries reached through the town scene root's event_data; the theater event keeps its
 * countdown in the second byte of the current entry. */
typedef struct TownEntryStatus {
    u8 pad_00;
    u8 countdown;
    u8 counter; /* Library action sets two and clears its script flag at zero. */
    u8 pad_03;
    u8 state;
    u8 pad_05[3];
} TownEntryStatus;

void decrement_entry_counter_if_flag(void);

/* Both scene choice callbacks return the start of a terminated spawn list. */
typedef TownSpawnEntry TownSceneCopiedState;

TownSpawnEntry *copy_indexed_entry_to_state(s32 entry_index);

struct TownObjectSet;
extern struct TownObjectSet *scene_saved_choice_row;
extern s32 scene_saved_choice_index;

/* The library scene names the middle halfword of its three dependency flag IDs here. */
extern s16 scene_request_flag_id;

extern s32 D_80019A70[];

/* Linked copy of copy_indexed_entry_to_state. */
struct TownSceneCopiedState *func_80017F5C(s32);

#endif
