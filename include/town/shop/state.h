#ifndef TOWN_SHOP_STATE_H
#define TOWN_SHOP_STATE_H

struct TownObjectRecord;
struct MovingCollider;
void start_move_toward_view_reference(struct TownObjectRecord *object, struct MovingCollider *collider);

#include "town/shop/object.h"
#include "common.h"

struct PanelRectangleCommands;
/* set_monster_status_panel_height.c */
void set_monster_status_panel_height(struct PanelRectangleCommands *panel, s32 height);

struct DungeonItemEntry;
s32 set_item_menu_state_three(struct DungeonItemEntry *item);
s32 set_item_menu_record_state_five(struct DungeonItemEntry *item);
s32 set_item_menu_flag_and_return_one(u8 *entry_ids, struct DungeonItemEntry *unused_entry);

struct ShopWindow;
/* update_shop_page_edge_flags.c */
void update_shop_page_edge_flags(struct ShopWindow *window);

/* Functions and data declared for other files. */
s32 count_equipped_entries(struct DungeonItemEntry *entries);
struct StorageMenuObject;
s32 initialize_storage_window_resources(struct StorageMenuObject *menu, s32 entry_count);

#include "shared/item_menu.h"
ItemMenuPart *link_monster_status_display_entries(ItemMenuPart **parts);
s32 release_monster_status_request_handles(ShopFirstCallbackObject *owner);
void release_item_menu_child_object(ItemMenuObjectNode *menu_node);

/* Address-qualified entries of distinct diagnostic devkit builds. */

/* Additional diagnostic copies recovered while resolving import floors. */

void apply_shop_transaction(struct DungeonItemEntry *entries, s32 entry_mode);
void fade_out_shop_window(struct ShopWindow *window);

#endif
