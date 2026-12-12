#ifndef TOWN_PERSON_ENTITY_DISPLAY_OWNER_G00624_H
#define TOWN_PERSON_ENTITY_DISPLAY_OWNER_G00624_H
/* Entity display owner. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B678C, CL:town/func_800B6858, CL:town/func_800B6980, CL:town/func_800B6A28, CL:town/func_800B6BF0, CL:town/func_800B6C88, CL:town/func_800B6D34. */

#include "common.h"
#include "m2c_compat.h"
#include "town/shop/storage_menu.h"

/* extern */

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

/* extern */

#include "engine/graphics.h"
void update_slot_menu_elements(StorageMenuObject *, EntityDisplayLayout *, s32);
/* extern */
void copy_contiguous_display_blocks(SpritePartTexture *);
/* extern */
void copy_display_template_blocks(SpritePartTexture *);
/* extern */
void func_800B426C(void *);
/* extern */
extern EntityDisplayLayout storage_menu_command_layouts[5];
extern M2C_UNK entity_display_gradient_color;
/* arg0 in bind_storage_menu_object_color_update; pointer addresses record offset 0x10 */
void initialize_entity_display_parts(ItemMenuDisplayLinks *links, StorageDisplayBlock *part, ItemMenuDisplayPosition *vector);

/* Functions defined in this translation unit. */
void initialize_storage_menu_parts(StorageMenuObject *owner);
void load_entity_display_data(StorageMenuObject *object);
void bind_storage_menu_object_color_update(StorageMenuObject *object, ObjectNodeHeader *owner);
void initialize_entity_display_owner(StorageMenuObject *object, ObjectNodeHeader *owner);

#endif
