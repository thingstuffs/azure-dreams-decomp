#ifndef TOWN_PERSON_ENTITY_DISPLAY_OWNER_G00624_H
#define TOWN_PERSON_ENTITY_DISPLAY_OWNER_G00624_H
/* Set-up of the storage item menu: its owner and first update, its display parts and the layouts of its five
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
void update_slot_menu_elements(StorageMenuObject *, EntityDisplayLayout *, s32);

void copy_contiguous_display_blocks(ShopDisplayShortList *list);

void copy_display_template_blocks(ShopDisplayLongList *list);

void func_800B426C(void *);

extern EntityDisplayLayout storage_menu_command_layouts[5];
extern u8 entity_display_gradient_color[3];
/* initialize_storage_item_menu_display passes the links, display and position of its StorageMenuObject */
void initialize_entity_display_parts(ItemMenuDisplayLinks *links, MenuDisplayBlock *part, ItemMenuDisplayPosition *vector);

void initialize_storage_menu_parts(StorageMenuObject *owner);
void load_entity_display_data(StorageMenuObject *object);
void bind_storage_menu_object_color_update(StorageMenuObject *object, ObjectNodeHeader *owner);
void initialize_storage_item_menu_display(StorageMenuObject *object, ObjectNodeHeader *owner);

#endif
