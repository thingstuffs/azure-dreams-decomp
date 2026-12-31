#ifndef TOWN_SHOP_MONSTER_STATUS_MONSTER_STATUS_DISPLAY_CHAINS_H
#define TOWN_SHOP_MONSTER_STATUS_MONSTER_STATUS_DISPLAY_CHAINS_H
/* Link the 24 main status parts after the owner, then append the display entries. */

#include "town/shop/object.h"
#include "common.h"
#include "shared/item_menu.h"

extern u8 monster_status_chain_indices[];

void init_display_entry(struct ActorRecord *, ItemMenuPart **, SpritePartCommand *);

void init_monster_display_entry(struct ActorRecord *, ItemMenuPart **, SpritePartCommand *);

ItemMenuPart *link_monster_status_main_entries(ItemMenuPart **nodes);
void join_monster_status_display_chains(ItemMenuPart *owner, ItemMenuPart **parts);
void build_monster_status_display(ShopFirstCallbackObject *status);

#endif
