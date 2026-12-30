#ifndef TOWN_MENU_STORAGE_COMMAND_MENU_CLEANUP_H
#define TOWN_MENU_STORAGE_COMMAND_MENU_CLEANUP_H
/* Mark both label objects for each of the five storage commands for removal. */

#include "common.h"
#include "shared/object_flags.h"
struct StorageMenuObject;

#include "slus.h"

void release_paired_entry_objects(struct StorageMenuObject *owner);

#endif
