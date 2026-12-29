#ifndef TOWN_SCENE_SERVICE_CACHE_SCALED_SERVICE_RESULT_G00738_H
#define TOWN_SCENE_SERVICE_CACHE_SCALED_SERVICE_RESULT_G00738_H
/* Cache three quarters of the Medicinal Herb buy price or give the player a herb. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/shop/object/lshop_g00008.h"

typedef s32 (*Callback)(s8 *);

#include "town/scene/service/price_threshold_data.h"

u32 cache_three_quarters_medicinal_herb_price(void);
void give_herb_item(void);

#endif
