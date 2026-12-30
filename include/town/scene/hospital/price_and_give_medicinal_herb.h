#ifndef TOWN_SCENE_HOSPITAL_PRICE_AND_GIVE_MEDICINAL_HERB_H
#define TOWN_SCENE_HOSPITAL_PRICE_AND_GIVE_MEDICINAL_HERB_H
/* Cache three quarters of the Medicinal Herb buy price or give the player a herb. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/common/carried_item_list.h"

typedef s32 (*Callback)(s8 *);

#include "town/scene/service/price_threshold_data.h"

u32 cache_three_quarters_medicinal_herb_price(void);
void give_herb_item(void);

#endif
