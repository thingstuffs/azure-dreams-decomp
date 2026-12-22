/* Append flagged entries and follow four linked entries. */
#ifndef TOWN_SCENE_FLAGGED_ENTRY_FOLLOWUP_G00725_H
#define TOWN_SCENE_FLAGGED_ENTRY_FOLLOWUP_G00725_H

#include "common.h"

/* This code exists twice: it is a copy of the module that holds buy_flagged_entries
 * (src/town/system/shop_value_dispatch.c), the same apart from addresses. The function here mirrors
 * buy_flagged_entries. */
/* = apply_shop_transaction of the reference module (src/town/shop/state/set_lshop_special_flag_g00699.c). */
extern void lookup_entry_with_default_fallback(void *entries, s32 entry_mode);

/* Functions defined in this file. */
#include "town/scene.h"

#endif
