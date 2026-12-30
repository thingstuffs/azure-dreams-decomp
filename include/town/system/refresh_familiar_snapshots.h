#ifndef TOWN_SYSTEM_REFRESH_FAMILIAR_SNAPSHOTS_H
#define TOWN_SYSTEM_REFRESH_FAMILIAR_SNAPSHOTS_H
/* State entry processing declarations. */

#include "common.h"


#include "town/person/object.h"

#include "town/data.h"
#include "slus/data.h"
#include "town/script/sync_resident_flags_with_hut_familiars.h"

void refresh_entity_slot_snapshot(struct TownSlotSnapshot *snapshot);
void refresh_active_slot_snapshots(void);
void refresh_item_list_snapshots(void);
void refresh_all_snapshots(void);

#endif
