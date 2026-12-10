#ifndef TOWN_SHOP_CALLBACKS_API_H
#define TOWN_SHOP_CALLBACKS_API_H
#include "common.h"

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
#include "shared/entity.h"
struct ShopEmbeddedDataObject;
struct MovingCollider;
struct TownObjectRecord;
void increase_shop_subrecord_value(struct ShopEmbeddedDataObject *record_data);
void move_item_to_shop_target_and_store(struct TownObjectRecord *object, struct MovingCollider *context, ObjectPosition *motion);
void fade_entry_to_neutral(void *sub_object);

#endif
