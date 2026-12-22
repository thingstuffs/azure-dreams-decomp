#ifndef TOWN_SHOP_ITEM_H
#define TOWN_SHOP_ITEM_H
#include "town/shop/item_menu_cursor_transition_g00601.h"
struct ItemMenuTransition;
/* Prototypes of the functions defined in src/town/shop/item/. */

#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/item_menu.h"
#include "shared/object_node.h"

struct ItemMenuObject;
struct ItemMenuPart;
struct ItemMenuTransition;
struct ItemMenuDisplayLinks;
struct S_800AFF00_4;
struct S_800B0700_0;
struct ShopWindow;

struct DungeonItemEntry;
void *allocate_and_initialize_shop_object(struct DungeonItemEntry *item);

/* allocate_paged_shop_item_list.c */
void *allocate_paged_shop_item_list(ObjectNodeHeader *parent, s32 selected_index, s32 item_count, s32 page_index, s32 last_page, struct DungeonItemEntry *item_base, s32 display_mode);

/* change_item_menu_selection.c */
void change_item_menu_selection(ObjectNodeHeader *object, s32 value_arg, s32 reset_value);

/* clear_item_menu_entry_groups.c */
void clear_item_menu_entry_groups(ItemMenuPart **parts);

/* init_item_menu_sub_record_pair.c */
void init_item_menu_sub_record_pair(struct OutlinedGradientCommands *commands);

/* dispatch_item_menu_entry_callback.c */
s32 dispatch_item_menu_entry_callback(ItemMenuTransition *transition, struct DungeonItemEntry *callback_arg);

/* find_item_by_key_pair.c */
struct DungeonItemEntry *find_item_by_key_pair(s32 first_key, s32 second_key);

/* get_item_chk.c */
s32 get_item_chk(void);

/* get_item_menu_table_entry.c */
char *get_item_menu_table_entry(s32 index);

/* initialize_item_menu_linked_blocks.c */
void initialize_item_menu_linked_blocks(ItemMenuDisplayLinks *links, ItemMenuDisplayBlock *primary, ItemMenuDisplayPosition *secondary);

/* init_item_menu_list_position.c */
void init_item_menu_list_position(ItemMenuTransition *vectors, struct ItemMenuDisplayLinks *config, s32 *position_data, s32 *secondary_data, s32 x, s32 y);

/* initialize_item_menu_list_display.c */
void initialize_item_menu_list_display(ItemMenuTransition *objectData, ObjectNodeHeader *owner, s32 listConfig, s32 entryCount, s32 x, s32 y, u8 *entryIds);

/* initialize_item_menu_list_entries.c */
void initialize_item_menu_list_entries(struct ItemMenuTransition *list);

/* initialize_item_menu_panel_rectangle.c */
struct PanelRectangleCommands;
void initialize_item_menu_panel_rectangle(struct PanelRectangleCommands *panel);

/* initialize_item_menu_record_fields.c */
void initialize_item_menu_record_fields(ItemMenuTransition *transition, ObjectNodeHeader *owner, s32 value_34, s32 value_28, u8 *entry_ids);

/* initialize_item_menu_scene_value.c */
s32 initialize_item_menu_scene_value(struct DungeonItemEntry *item);

/* invoke_item_menu_object_callback.c */
s32 invoke_item_menu_object_callback(ObjectNodeHeader *object, struct DungeonItemEntry *callback_arg);

/* item_menu_no_op.c */
void item_menu_no_op(struct ItemMenuPart **parts, struct ItemMenuObject *object);

/* item_menu_return_zero.c */
s32 item_menu_return_zero(void);

/* layout_item_menu_lower_item_columns.c */
void layout_item_menu_lower_item_columns(ItemMenuPart **parts);

/* layout_item_menu_lower_pair_columns.c */
void layout_item_menu_lower_pair_columns(ItemMenuPart **parts);

/* layout_item_menu_upper_pair_columns.c */
void layout_item_menu_upper_pair_columns(ItemMenuPart **parts);

/* link_item_menu_display_entries.c */
ItemMenuPart *link_item_menu_display_entries(ItemMenuPart **entries);

/* populate_current_item_menu_page.c */
void populate_current_item_menu_page(ItemMenuObject *menu);

/* populate_item_menu_lower_entries.c */
void populate_item_menu_lower_entries(ItemMenuObject *menu);

/* populate_item_menu_page_entries.c */
void populate_item_menu_page_entries(ItemMenuPart **parts, ItemMenuObject *object);

/* populate_shop_item_rows.c */
void populate_shop_item_rows(struct ShopWindow *ctx);

/* process_item_menu_selected_entry.c */
void process_item_menu_selected_entry(ItemMenuObject *menu);

/* release_item_menu_record_child.c */
void release_item_menu_record_child(ItemMenuState *menu_state);

/* schedule_item_menu_child_release.c */
void schedule_item_menu_child_release(ObjectNodeHeader *object);

/* serch_item_plown.c */
s32 serch_item_plown(s32 item_kind, s32 item_type);

/* set_item_menu_release_callback.c */
void set_item_menu_release_callback(ItemMenuStateNode *owner);

/* set_item_menu_entry_coordinates.c */
void set_item_menu_entry_coordinates(ItemMenuObject *object);

/* set_item_menu_record_active.c */
void set_item_menu_record_active(ItemMenuObjectNode *menu_node);

/* set_item_menu_secondary_handler.c */
void set_item_menu_secondary_handler(ItemMenuStateNode *owner);

/* tick_item_menu_selection_delay.c */
void tick_item_menu_selection_delay(struct ItemMenuTransition *transition);

/* start_item_menu_cursor.c */
void start_item_menu_cursor(ItemMenuObject *object);

/* update_item_menu_record_g01150.c */
void refresh_item_menu_page(ItemMenuObject *menu);
ObjectNodeHeader *open_selected_item_display(ItemMenuObject *menu);
void retry_open_item_display(ItemMenuObject *record_data);
void update_item_menu_selection(ItemMenuObject *obj);
void update_item_menu_frame(ItemMenuObject *entity);
void advance_item_menu_open_ramp(ItemMenuObject *object);

extern u8 home_rank_item_last_indices[];
extern char *item_menu_entry_labels[];

extern const RECT item_menu_gradient_panel_rectangle;

/* Linked copies of clear_item_menu_entry_groups. */
void func_800B39E4(struct ItemMenuPart **);
void func_800B5020(struct ItemMenuPart **);

#endif
