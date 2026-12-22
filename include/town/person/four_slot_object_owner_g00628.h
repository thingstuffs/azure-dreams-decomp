#ifndef TOWN_PERSON_FOUR_SLOT_OBJECT_OWNER_G00628_H
#define TOWN_PERSON_FOUR_SLOT_OBJECT_OWNER_G00628_H
/* Four slot object owner. */

#include "common.h"
#include "town/shop/storage_menu.h"
#include "shared/item_menu.h"




#include "town/data.h"
extern void func_800B3558(void *);
extern void func_800B474C(void *);
extern void func_800B49A8(void *);
extern void func_800B4A60(void *);
void advance_storage_open_ramp(StorageMenuObject *object);

/* Functions defined in this file. */
void update_storage_cursor_and_fade_indicators(StorageOwner *storage);
void initialize_four_slot_object(StorageMenuObject *obj);
void bind_storage_display_object(StorageMenuObject *object, ObjectNodeHeader *owner);
void initialize_four_slot_object_owner(StorageMenuObject *object, ObjectNodeHeader *owner);

#endif
