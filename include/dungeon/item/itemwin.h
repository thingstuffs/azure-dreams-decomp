#ifndef DUNGEON_OVL_1830850_H
#define DUNGEON_OVL_1830850_H
struct ItemMenuPart;
struct DisplayPositionWords;
#include "common.h"
#include "shared/menu_display.h"
#include "shared/game_work.h"
#include "m2c_compat.h"
#include "records/Rec_func_80025850_arg0.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
typedef void (*DispatchFunc)(void *context, void *self);
typedef struct {
    u8 pad0[0xC];
    s32 value;
    u8 pad10[4];
} ovl_1830850_818108B8_ItemRecord;
typedef struct {
    u8 pad0[0xC];
    ovl_1830850_818108B8_ItemRecord *records;
    u8 pad10[4];
} ovl_1830850_818108B8_ItemCategory;
typedef struct ovl_1830850_818108B8_S_800258B8_0 {
    u8 pad_00[0xC];
    s32 unk_0C;
    u8 pad_10[0x4];
    s32 unk_14;
    u8 pad_18[0x70];
    s32 unk_88;
} ovl_1830850_818108B8_S_800258B8_0;
typedef struct ovl_1830850_818108B8_S_800258B8_1 {
    u8 pad_00[0x8];
    s32 unk_08;
    u8 pad_0C[0x10];
    s32 unk_1C;
} ovl_1830850_818108B8_S_800258B8_1;
typedef struct ovl_1830850_818109CC_S_800259CC_2 {
    u8 pad_00[0x28];
    s32 unk_28;
} ovl_1830850_818109CC_S_800259CC_2;
typedef struct {
    u8 f0;
    u8 f1;
    u8 f2;
    s8 f3;
    s32 f4;
    u8 pad[2];
    u8 f10;
    u8 f11;
} ovl_1830850_81810C6C_Entry;
typedef struct ovl_1830850_81810CD8_S_80025CD8_0 {
    u8 unk_00;
    s8 unk_01;
    s8 unk_02;
    s8 unk_03;
    s32 unk_04;
    u8 pad_08[0x2];
    s8 unk_0A;
    s8 unk_0B;
} ovl_1830850_81810CD8_S_80025CD8_0;
#define M2C_FIELD(expr, type_ptr, offset) (*(type_ptr)((s8 *)(expr) + (offset)))
typedef struct S_800491F4 S_800491F4;
/* The head places the whole chain. The linked parts each supply their own position. */
typedef struct ItemWindowDrawRoot {
    s32 draw_commands;
    MenuDisplayBlock *block;
    DisplayPositionWords *vector;
    struct ItemMenuPart *next;
} ItemWindowDrawRoot;

/* Inventory editor body allocated by create_item_window. */
typedef struct ItemWindowBody {
    s32 opening_step;
    s32 repeat_ticks;
    s32 selected_action;
    s32 item_kind;
    s32 enabled;
    ObjectNodeHeader *owner;
    u8 pad_18[4];
    MenuDisplayBlock display;
    DisplayPositionWords position;
    DisplayPositionWords part_vector;
    ItemWindowDrawRoot draw_root;
    struct ItemMenuPart **parts;
    s32 buffers[7];
    u8 *commands;
} ItemWindowBody;
typedef struct ovl_1830850_81811168_DungeonObj81811168 {
    u8 pad00[0xC];
    ItemWindowDrawRoot *draw_root;
    u8 pad10[0xE];
    u16 flags1E;
    ItemWindowBody body;
} ovl_1830850_81811168_DungeonObj81811168;
typedef struct ovl_1830850_81811250_S_80026250_0 {
    u8 pad_00[0x14];
    void **unk_14; /* handle slot of an object later flagged by flag_optional_object_for_removal */
} ovl_1830850_81811250_S_80026250_0;
extern DispatchFunc inventory_menu_handlers[];
extern ovl_1830850_818108B8_ItemCategory item_category_groups[];
extern void free_item_data_slot(int first_value, int second_value);
extern void strcpy();
extern s32 has_text_editor_content(s32);
extern u8 inventory_default_entry_data[];
extern void SD_Call(s32 value);
extern void install_mode_gated_callback(void *object);
extern s32 advance_index_with_single_wrap(s32 selection_step, s32 unk8, s32 value);
extern u8 D_800789B8[9];
extern s32 inventory_shared_entry_value;
extern u8 item_window_chain_indices[13];

extern u8 D_80078C10[9];
extern u8 item_window_row_widget_resource[9];
extern u8 item_window_editor_command_labels[9];
extern void *func_8004DC14(void *, s32);
#include "engine/util/field_buffer.h"
#include "engine/sprite.h"
extern void set_menu_part_vectors(struct ItemMenuPart **entries, struct DisplayPositionWords *value, s32 count);
extern void register_node(ovl_1830850_81811168_DungeonObj81811168 *, void *);
extern void release_null_terminated_entries(void *);
#include "engine/graphics.h"
void flag_optional_object_for_removal(void *object);
void dispatch_item_window_action(void *context, s32 handler_index);
void set_item_window_cursor_row(struct ItemMenuPart **parts, s32 index);
s32 inventory_menu_returns_zero(void *menu);
void restore_item_text_before_edit(void *item_object);
void select_item_window_entry_data(void *object);
s32 is_final_action_text_empty(Rec_func_80025850_arg0 *context);
void handle_item_window_input(ItemWindowBody *menu);
void update_inventory_menu(void *menu);
void step_inventory_open_animation(ItemWindowBody *entity);
void clear_item_window_entry_data(struct ItemMenuPart **parts);
void set_item_window_entry_default_data(struct ItemMenuPart **parts);
void *init_action_row_sprites(void *entryBuffer);
void init_large_editor_descriptor(ovl_1830850_81810CD8_S_80025CD8_0 *packet);
void init_item_window_display_defaults(void *unused, ItemWindowDrawRoot *owner, MenuDisplayBlock *patch,
                                       DisplayPositionWords *state);
void initialize_item_window_layout(ItemWindowBody *source, struct ItemMenuPart **owners);
void initialize_text_editor_context(void *object, s32 range_start, s32 initial_value, s32 text_addr);
void init_item_window_object(void *object, s32 init_value, s32 init_value_2, s32 init_value_3);
s32 allocate_item_window_buffers(ItemWindowBody *state, s32 input);
void release_item_window_handle(ovl_1830850_81811250_S_80026250_0 *context);
void enable_item_window(s32 object_addr);
#endif
