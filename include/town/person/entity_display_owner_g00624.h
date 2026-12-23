#ifndef TOWN_PERSON_ENTITY_DISPLAY_OWNER_G00624_H
#define TOWN_PERSON_ENTITY_DISPLAY_OWNER_G00624_H
/* Entity display owner. */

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
/* arg0 in bind_storage_menu_object_color_update; pointer addresses record offset 0x10 */
void initialize_entity_display_parts(ItemMenuDisplayLinks *links, StorageDisplayBlock *part, ItemMenuDisplayPosition *vector);

/* Functions defined in this file. */
void initialize_storage_menu_parts(StorageMenuObject *owner);
void load_entity_display_data(StorageMenuObject *object);
void bind_storage_menu_object_color_update(StorageMenuObject *object, ObjectNodeHeader *owner);
void initialize_entity_display_owner(StorageMenuObject *object, ObjectNodeHeader *owner);

#endif
