#ifndef TOWN_SCENE_COMMON_CARRIED_ITEM_LIST_H
#define TOWN_SCENE_COMMON_CARRIED_ITEM_LIST_H
/* Lshop. Shared declarations. */

#include "common.h"
#include "shared/town_root.h"
#include "shared/record_ptrs.h"

typedef void TownFatal1(s32) __attribute__((noreturn));

#include "shared/dungeon_item_entries.h"

extern char lshop_assert_filename[];

extern char lshop_assert_format[16];

#include "town/shop/object.h"

#endif
