#ifndef DUNGEON_MENU_CALLBACK_POSITION_UPDATES_G00373_H
#define DUNGEON_MENU_CALLBACK_POSITION_UPDATES_G00373_H
/* Callback position updates shared declarations. */

#include "common.h"
#include "m2c_compat.h"
#include "shared/object_node.h"
#include "shared/menu_display.h"

typedef void (*Func)(void *, MenuDisplayNode *);

typedef struct {
    u8 pad[0xC];
    s32 value;
} GlobalState;


/* arg0 in slide_menu_cursor_to_index */
struct DungeonMenuSetupBody;

typedef struct S_800DC724_1 {
    u16 unk_00;
    u16 unk_02;
} S_800DC724_1;




typedef void (*FinalFunc)(void *);

extern Func dungeon_menu_slot_callbacks[];
struct MenuTableSetup;
void set_object_value_and_negation(struct MenuTableSetup *object, s32 value);
extern short SD_Call(int flags);
extern u8 menu_cursor_target_positions[];

#include "dungeon/data.h"

/* Functions defined in this translation unit. */
void move_value_toward_target(struct DungeonMenuSetupBody *menu, s32 unused_coord, s32 unused_y);
void slide_menu_cursor_to_index(struct DungeonMenuSetupBody *state);
void update_state_activity_flags(struct DungeonMenuSetupBody *record);
void update_dungeon_menu_object(struct DungeonMenuSetupBody *menu);

#endif
