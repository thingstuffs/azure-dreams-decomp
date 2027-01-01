#ifndef TOWN_SHOP_GRID_MENU_H
#define TOWN_SHOP_GRID_MENU_H

#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/object_node.h"

/* Body state shared by grid-menu navigation and its countdown dispatcher. */
typedef struct GridMenuObject {
    /* 0x00 */ s32 result; /* the scene scripts read it when the shop has closed; no writer found */
    /* 0x04 */ s32 selected_index;
    /* 0x08 */ s32 entry_count;
    /* 0x0C */ s32 page;
    /* 0x10 */ s32 last_page;
    /* counts six updates down before the input starts, then the repeat while a direction is held */
    /* 0x14 */ s32 repeat_ticks;
    /* 0x18 */ s32 price_mode;
    /* 0x1C */ s32 multi_select_mode;
    /* 0x20 */ DungeonItemEntry *entry_base;
    /* 0x24 */ u8 pad_24[4];
    /* 0x28 */ ObjectNodeHeader *window_node;
    /* 0x2C */ ObjectNodeHeader *money_widget;
} GridMenuObject;

/* The second open_shop argument sets GridMenuObject.price_mode for listings and totals. */
enum ShopPriceMode {
    SHOP_PRICE_BUY = 0, /* Prices at which the player buys */
    SHOP_PRICE_SELL = 1, /* Prices at which the player sells */
};

#endif
