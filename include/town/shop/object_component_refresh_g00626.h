#ifndef TOWN_SHOP_OBJECT_COMPONENT_REFRESH_G00626_H
#define TOWN_SHOP_OBJECT_COMPONENT_REFRESH_G00626_H
/* Mark both label objects for each of the five storage commands for removal. */

#include "common.h"
#include "shared/object_flags.h"
struct StorageMenuObject;

#include "slus.h"

void release_paired_entry_objects(struct StorageMenuObject *owner);

#endif
