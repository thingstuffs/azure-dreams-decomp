#ifndef TOWN_SHOP_CALLBACKS_API_H
#define TOWN_SHOP_CALLBACKS_API_H
#include "common.h"

/* Callbacks for opening the shop, moving an item to a hut slot and fading the storage menu. */
#include "shared/entity.h"
struct ShopWindow;
struct MovingCollider;
struct TownObjectRecord;
void advance_shop_window_opening(struct ShopWindow *window);
void move_item_into_hut_slot(struct TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *motion);
struct StorageMenuObject;
void fade_entry_to_neutral(struct StorageMenuObject *menu);

#endif
