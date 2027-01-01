#ifndef TOWN_SHOP_STORAGE_COMMAND_DISPLAY_SETUP_H
#define TOWN_SHOP_STORAGE_COMMAND_DISPLAY_SETUP_H
/* Set-up of the storage command menu: its owner and first update, its display parts and the layouts of its five
 * commands. */

#include "common.h"
#include "town/shop/display_template_data.h"
#include "town/shop/storage_menu.h"

typedef struct EntityDisplayLayout {
    char *label;
    u16 frame_x;
    u16 frame_y;
    u16 icon_x;
    u16 icon_y;
    u16 label_x;
    u16 label_y;
    void *icon_handler;
} EntityDisplayLayout;

#include "engine/graphics.h"
void init_storage_command_slot(StorageMenuObject *, EntityDisplayLayout *, s32);

void copy_contiguous_display_blocks(ShopDisplayShortList *list);

void copy_display_template_blocks(ShopDisplayLongList *list);

void copy_display_template_blocks_b(void *);

extern EntityDisplayLayout storage_menu_command_layouts[5];
extern u8 entity_display_gradient_color[3];
/* init_storage_command_menu passes the links, display and position of its StorageMenuObject */
void init_entity_display_parts(ItemMenuDisplayLinks *links, MenuDisplayBlock *part, ItemMenuDisplayPosition *vector);

void init_storage_command_strip_parts(StorageMenuObject *menu);
void init_storage_command_display(StorageMenuObject *object);
void bind_storage_menu_object_color_update(StorageMenuObject *object, ObjectNodeHeader *owner);
void init_storage_command_menu(StorageMenuObject *object, ObjectNodeHeader *owner);

#endif
