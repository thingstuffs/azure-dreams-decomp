#ifndef TOWN_SCENE_SERVICE_CACHE_SCALED_SERVICE_RESULT_G00738_H
#define TOWN_SCENE_SERVICE_CACHE_SCALED_SERVICE_RESULT_G00738_H
/* Cache scaled service result. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/ll34_581000_80016000:80017FB8, PD:town/ll34_594800_80016000:80019268. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/shop/object/lshop_g00008.h"

typedef s32 (*Callback)(s8 *);

extern u32 scene_item_price_threshold;
extern void func_800168BC(const Copy4 *input);

/* Functions defined in this translation unit. */
u32 invoke_state_callback(void);
void give_herb_item(void);

#endif
