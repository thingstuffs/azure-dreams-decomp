#ifndef TOWN_SHOP_ITEM_H
#define TOWN_SHOP_ITEM_H
#include "town/shop/item_menu_cursor_transition_g00601.h"
struct ItemMenuTransition;
/* Prototypes of the shop's item routines, with the one that makes an item's value text. */

#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/item_menu.h"
#include "shared/object_node.h"
#include "shared/sprite_part_command.h"

struct ItemMenuObject;
struct ItemMenuPart;
struct ItemMenuTransition;
struct ItemMenuDisplayLinks;
struct ShopWindow;

struct DungeonItemEntry;
SpritePartTexture *create_shop_item_text(struct DungeonItemEntry *item);

/* allocate_paged_shop_item_list.c */
ObjectNodeHeader *create_paged_shop_item_list(ObjectNodeHeader *parent, s32 selected_index, s32 item_count,
                                              s32 page_index, s32 last_page, struct DungeonItemEntry *item_base,
                                              s32 display_mode);

/* change_item_menu_selection.c */
void change_item_menu_selection(ObjectNodeHeader *object, s32 row_step, s32 transition_duration);

/* clear_item_menu_entry_groups.c */
void clear_item_menu_entry_groups(ItemMenuPart **parts);

/* creation.c */
void init_item_menu_sub_record_pair(struct OutlinedGradientCommands *commands);

/* dispatch_item_menu_entry_callback.c */
s32 dispatch_item_menu_entry_callback(ItemMenuTransition *transition, struct DungeonItemEntry *callback_arg);

/* find_stored_item.c */
struct DungeonItemEntry *find_stored_item(s32 item_id, s32 item_kind);

/* get_item_chk.c */
s32 get_item_chk(void);

/* get_item_menu_table_entry.c */
char *get_item_menu_table_entry(s32 index);

/* initialize_item_menu_linked_blocks.c */
void init_item_menu_linked_blocks(ItemMenuDisplayLinks *links, MenuDisplayBlock *display,
                                  ItemMenuDisplayPosition *position);

/* init_item_menu_list_position.c */
void init_item_menu_list_position(ItemMenuListMotion *motion, struct ItemMenuDisplayLinks *config,
                                  MenuDisplayBlock *display, ItemMenuDisplayPosition *position, s32 x, s32 y);

/* creation.c */
void init_item_menu_list_display(ItemMenuTransition *list_display, ObjectNodeHeader *owner, s32 item_index,
                                 s32 entryCount, s32 x, s32 y, u8 *entryIds);

/* initialize_item_menu_list_entries.c */
void init_item_menu_list_entries(struct ItemMenuTransition *list);

/* initialize_item_menu_panel_rectangle.c */
struct PanelRectangleCommands;
void init_item_menu_panel_rectangle(struct PanelRectangleCommands *panel);

/* creation.c */
void init_item_menu_record_fields(ItemMenuTransition *transition, ObjectNodeHeader *owner, s32 item_index,
                                  s32 entry_count, u8 *entry_ids);

/* set_item_menu_state_seven.c */
s32 set_item_menu_state_seven(struct DungeonItemEntry *item);

/* invoke_item_menu_object_callback.c */
s32 invoke_item_menu_object_callback(ObjectNodeHeader *object, struct DungeonItemEntry *callback_arg);

/* item_menu_no_op.c */
void noop_item_menu_page(struct ItemMenuPart **parts, struct ItemMenuObject *object);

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

/* populate_item_menu_icons.c */
void populate_item_menu_icons(ItemMenuObject *menu);

/* populate_item_menu_page_entries.c */
void populate_item_menu_page_entries(ItemMenuPart **parts, ItemMenuObject *object);

/* window_rows.c */
void populate_shop_item_rows(struct ShopWindow *ctx);

/* initialize_item_menu_page.c */
void init_item_menu_page(ItemMenuObject *menu);

/* release_item_menu_record_child.c */
void release_item_menu_record_child(ItemMenuState *menu_state);

/* schedule_item_menu_child_release.c */
void schedule_item_menu_child_release(ObjectNodeHeader *object);

/* serch_item_plown.c */
s32 serch_item_plown(s32 item_id, s32 item_kind);

/* set_item_menu_release_callback.c */
void set_item_menu_release_callback(ObjectNodeHeader *owner);

/* position_item_menu_cursors.c */
void position_item_menu_cursors(ItemMenuObject *object);

/* set_item_menu_record_active.c */
void set_item_menu_record_active(ItemMenuObjectNode *menu_node);

/* set_item_menu_secondary_handler.c */
void set_item_menu_secondary_handler(ObjectNodeHeader *owner);

/* tick_item_menu_selection_delay.c */
void tick_item_menu_selection_delay(struct ItemMenuTransition *transition);

/* start_item_menu_cursor.c */
void start_item_menu_cursor(ItemMenuObject *object);

/* inventory_input_and_page_updates.c */
void refresh_item_menu_page(ItemMenuObject *menu);
ObjectNodeHeader *open_selected_item_display(ItemMenuObject *menu);
void retry_open_item_display(ItemMenuObject *menu);
void update_item_menu_selection(ItemMenuObject *obj);
void update_item_menu_frame(ItemMenuObject *entity);
void update_item_menu_open_ramp(ItemMenuObject *object);

extern char *item_menu_entry_labels[];

extern const RECT item_menu_gradient_panel_rectangle;

/* Linked copies of clear_item_menu_entry_groups. */
void clear_item_menu_entry_groups_b(struct ItemMenuPart **);
void clear_item_menu_entry_groups_c(struct ItemMenuPart **);

/* invoke_item_menu_object_callback returns the action to take after confirmation. */
enum ItemRequestResult {
    ITEM_REQUEST_KEEP_OPEN = 0, /* Leave the menu and its child in place */
    ITEM_REQUEST_RELEASE_CHILD = 1, /* Schedule release of just the child display */
    ITEM_REQUEST_RELEASE_MENU = 2, /* Schedule release of the entire item menu */
};

#endif
