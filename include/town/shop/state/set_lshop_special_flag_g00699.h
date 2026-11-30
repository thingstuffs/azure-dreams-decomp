#ifndef TOWN_SHOP_STATE_SET_LSHOP_SPECIAL_FLAG_G00699_H
#define TOWN_SHOP_STATE_SET_LSHOP_SPECIAL_FLAG_G00699_H
/* Set lshop special flag. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8032E634, CL:town/func_8032E6A8, CL:town/func_8032E9EC. */

#include "common.h"
#include "script_symbols.h"
#include "m2c_compat.h"
#include "town/player/script_flags.h"

/* extern */
typedef struct S_800191EC_0 {
    u8 unk_00;
    u8 unk_01;
} S_800191EC_0;

#include "town/shop/object.h"

/* Functions defined in this translation unit. */
void set_water_medal_sold_flag(S_800191EC_0 *record);
#include "town/shop/state.h"
#include "town/system.h"

#endif
