#ifndef TOWN_SCENE_SERVICE_CACHE_SCALED_SERVICE_RESULT_G00738_H
#define TOWN_SCENE_SERVICE_CACHE_SCALED_SERVICE_RESULT_G00738_H
/* Cache scaled service result. Shared declarations. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/shop/object/lshop_g00008.h"

typedef s32 (*Callback)(s8 *);

#include "town/scene/service/price_threshold_data.h"

/* Functions defined in this file. */
u32 invoke_state_callback(void);
void give_herb_item(void);

#endif
