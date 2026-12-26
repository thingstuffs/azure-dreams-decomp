#ifndef DUNGEON_OVL_1830850_H
#define DUNGEON_OVL_1830850_H
struct ItemMenuPart;
struct ObjectNodeHeader;
struct ItemViewBody;
#include "common.h"
#include "shared/menu_display.h"
#include "shared/item_menu.h"
#include "slus/display_commands.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
struct ItemWindowBody;
/* An action of the item window; the result is not read. */
typedef s32 (*ItemWindowAction)(struct ItemWindowBody *window);
/* Inventory editor body allocated by create_item_window. */
typedef struct ItemWindowBody {
    s32 opening_step;
    s32 repeat_ticks;
    s32 selected_action;
    s32 item_kind;
    s32 enabled;
    ObjectNodeHeader *owner;
    struct ItemViewBody *owner_body;
    MenuDisplayBlock display;
    ItemMenuDisplayPosition position;
    ItemMenuDisplayPosition part_vector;
    MenuPartsDrawRoot draw_root;
    struct ItemMenuPart **parts;
    void *buffers[7];
    ColorCommand *commands;
    char text_backup[16];
    char *item_text;
} ItemWindowBody;
extern ItemWindowAction inventory_menu_handlers[];
extern u8 inventory_default_entry_data[];
#include "shared/audio_commands.h"
extern void install_mode_gated_callback(struct ObjectNodeHeader *object);
extern s32 inventory_shared_entry_value;
extern u8 item_window_chain_indices[13];

extern u8 item_window_part_0_widget_resource[9];
extern u8 item_window_row_widget_resource[9];
extern u8 item_window_editor_command_labels[9];
extern void *func_8004DC14(const char *text, s32 glyph_style);
#include "engine/util/field_buffer.h"
#include "engine/sprite.h"
#include "engine/node/registration.h"
#include "engine/graphics.h"
#include "dungeon/menu.h"
void dispatch_item_window_action(ItemWindowBody *window, s32 handler_index);
void set_item_window_cursor_row(struct ItemMenuPart **parts, s32 index);
s32 inventory_menu_returns_zero(ItemWindowBody *menu);
void restore_item_text_before_edit(ItemWindowBody *item_object);
s32 store_item_text_if_changed(ItemWindowBody *window);
void select_item_window_entry_data(ItemWindowBody *window_body);
s32 is_final_action_text_empty(ItemWindowBody *window);
void handle_item_window_input(ItemWindowBody *menu);
void update_inventory_menu(ItemWindowBody *menu);
void step_inventory_open_animation(ItemWindowBody *entity);
void clear_item_window_entry_data(struct ItemMenuPart **parts);
void set_item_window_entry_default_data(struct ItemMenuPart **parts);
ColorCommand *init_action_row_sprites(ColorCommand *entries);
void init_large_editor_descriptor(ColorCommand *packet);
void init_small_editor_descriptor(ColorCommand *packet);
void init_item_window_display_defaults(ItemWindowBody *unused, MenuPartsDrawRoot *owner, MenuDisplayBlock *patch,
                                       ItemMenuDisplayPosition *position);
void initialize_item_window_layout(ItemWindowBody *window, struct ItemMenuPart **owners);
void initialize_text_editor_context(ItemWindowBody *window, ObjectNodeHeader *owner, s32 initial_value, char *text);
void init_item_window_object(ItemWindowBody *window, ObjectNodeHeader *owner, s32 initial_value, char *text);
s32 allocate_item_window_buffers(ItemWindowBody *window, s32 entry_count);
void release_item_window_handle(struct ItemMenuPart **parts);
void enable_item_window(ObjectNodeHeader *node);
#endif
