#ifndef TOWN_SCENE_MODE_DATA_H
#define TOWN_SCENE_MODE_DATA_H

#include "common.h"
#include "town/scene/position_entry.h"

/* Current town scene dispatch mode at 0x8001967C. */
extern s32 scene_dispatch_mode_index;

/* Current town scene cell dispatch code at 0x80019AFC. */
extern s32 scene_cell_dispatch_code;

void set_scene_dispatch_mode_zero(void);

extern u8 restaurant_selector_three_response[];
extern s16 restaurant_entry_dispatch_guard_flag_id;
extern u8 *restaurant_mode_response_pointers[4];

extern ScenePositionEntry scene_mode_lookup_response_entries[];
extern s16 scene_mode_lookup_required_flags[];

#endif
