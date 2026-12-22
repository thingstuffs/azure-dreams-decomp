#ifndef TOWN_SHOP_OBJECT_COMPONENT_REFRESH_G00626_H
#define TOWN_SHOP_OBJECT_COMPONENT_REFRESH_G00626_H
/* Refresh paired object components and their high flags: shared declarations. */

#include "common.h"
#include "shared/object_flags.h"
struct StorageMenuObject;

#include "slus.h"

/* Functions defined in this file. */
void release_paired_entry_objects(struct StorageMenuObject *owner);

#endif
