#ifndef TOWN_SHOP_OBJECT_LSHOP_G00008_H
#define TOWN_SHOP_OBJECT_LSHOP_G00008_H
/* Lshop. Shared declarations. */
/* Original-file evidence: proven (string literals) - J1:town/image_2ab800#g0176, J1:town/image_3ef000#g0101, J1:town/ll34_400000_80016000#g0030, J1:town/ll34_51e000_80016000#g0057, J1:town/ll34_581000_80016000#g0013, J1:town/ll34_594800_80016000#g0051, J1:town/ll34_5ff000_80016000#g0033, J1:town/ll34_617000_80016000#g0038 (+2 more). */

#include "common.h"
#include "shared/town_root.h"
#include "shared/record_ptrs.h"
#include "m2c_compat.h"

typedef void TownFatal1(s32) __attribute__((noreturn));

#include "shared/dungeon_item_entries.h"

extern u8 D_8001605C[];

/* Shared import declarations; data casts preserve each measured view. */
extern u8 lshop_assert_format[16];

/* Functions defined in this translation unit. */
#include "town/shop/object.h"

void func_80018BE4(s32 slot_index);
void func_80018C58(void);

/* Linked copy of release_lshop_entry. */
void func_80016D08(s32);

/* Linked copy of compact_lshop_entry_list. */
void func_80016D7C(void);

#endif
