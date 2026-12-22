#ifndef TOWN_SHOP_STATE_ENTRY_PROCESSING_G00562_H
#define TOWN_SHOP_STATE_ENTRY_PROCESSING_G00562_H
/* State entry processing declarations. */

#include "common.h"


#include "town/person/object.h"

#include "town/data.h"
#include "slus/data.h"
#include "town/scene/paired_value_dispatch_g00647.h"

/* Functions defined in this file. */
void refresh_entity_slot_snapshot(struct TownSlotSnapshot *snapshot);
void refresh_active_slot_snapshots(void);
void refresh_item_list_snapshots(void);
void refresh_all_snapshots(void);

#endif
