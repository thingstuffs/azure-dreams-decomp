#ifndef TOWN_SHOP_ITEM_MOVE_MENU_SELECTION_AND_PAGING_H
#define TOWN_SHOP_ITEM_MOVE_MENU_SELECTION_AND_PAGING_H
/* The item menu's page change and entry change handlers, called by index. */

#include "common.h"

struct ObjectNodeHeader;
typedef void (*DispatchFunc)(struct ObjectNodeHeader *node);

/* The page change dispatcher passes the node itself to the selected entry. */
void update_and_finalize_record_node(struct ObjectNodeHeader *node);
extern DispatchFunc item_menu_page_change_handlers[];
extern DispatchFunc item_menu_entry_change_handlers[];
#include "engine/menu.h"

void dispatch_page_change_handler(struct ObjectNodeHeader *node, s32 handler_index);
void dispatch_entry_change_handler(struct ObjectNodeHeader *node, s32 handler_index);
struct ItemMenuInputObject;

#endif
