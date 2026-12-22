#ifndef TOWN_SHOP_MONSTER_STATUS_DISPLAY_CHAINS_G00632_H
#define TOWN_SHOP_MONSTER_STATUS_DISPLAY_CHAINS_G00632_H
/* Build and join monster status display chains: shared declarations. */

#include "town/shop/object.h"
#include "common.h"
#include "shared/item_menu.h"

extern u8 monster_status_chain_indices[];

void initialize_display_entry(struct ActorRecord *, ItemMenuPart **, SpritePartCommand *);

void func_800B640C(struct ActorRecord *, ItemMenuPart **, SpritePartCommand *);

/* Functions defined in this file. */
ItemMenuPart *link_monster_status_main_entries(ItemMenuPart **nodes);
void join_monster_status_display_chains(ItemMenuPart *owner, ItemMenuPart **source);
void build_monster_status_display(ShopFirstCallbackObject *object);

#endif
