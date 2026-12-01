#ifndef DUNGEON_MENU_CALLBACK_POSITION_UPDATES_G00373_H
#define DUNGEON_MENU_CALLBACK_POSITION_UPDATES_G00373_H
/* Callback position updates shared declarations. */

#include "common.h"
#include "m2c_compat.h"
#include "shared/object_node.h"

typedef struct MenuLinkEntry {
    s32 field0;
    s32 field4;
    s8 *field8;
    s32 fieldC;
} MenuLinkEntry;

typedef void (*Func)(void *, s32);

typedef struct {
    u8 pad[0xC];
    s32 value;
} GlobalState;

typedef struct S_800DC724_0 {
    u8 pad_00[0x3C];
    void * unk_3C;
    u8 pad_40[0x10];
    s32 unk_50;
    s32 unk_54;
    s32 unk_58;
} S_800DC724_0;

/* arg0 in slide_menu_cursor_to_index */
typedef struct S_800DC724_1 {
    u16 unk_00;
    u16 unk_02;
} S_800DC724_1;

typedef struct S_800DC724_2 {
    u8 pad_00[0x4];
    void * unk_04;
} S_800DC724_2;

/* holder in slide_menu_cursor_to_index */
typedef struct S_800DC724_3 {
    u8 pad_00[0x8];
    s16 unk_08;
    s16 unk_0A;
} S_800DC724_3;

typedef struct S_800DC82C_0 {
    u8 pad_00[0x38];
    s32 * unk_38;
    u8 pad_3C[0x18];
    s32 unk_54;
    u8 pad_58[0x4];
    s32 unk_5C;
} S_800DC82C_0;

typedef struct S_800DC888_0 {
    u8 pad_00[0x38];
    s32 * unk_38;
} S_800DC888_0;

typedef void (*FinalFunc)(void *);

extern Func dungeon_menu_slot_callbacks[];
extern void set_object_value_and_negation(void *, s32);
extern s32 link_indexed_entry_chain(s32, s32);
extern short SD_Call(int flags);
extern u8 menu_cursor_target_positions[];

#include "dungeon/data.h"

/* Functions defined in this translation unit. */
void move_value_toward_target(u8 *object_data, s32 unused_coord, s32 unused_y);
void slide_menu_cursor_to_index(S_800DC724_0 *state);
void update_state_activity_flags(S_800DC82C_0 *record);
void update_dungeon_menu_object(u8 *object);

#endif
