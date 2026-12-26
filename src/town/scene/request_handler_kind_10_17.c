#include "shared/item_ids.h"
#include "shared/town_building_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/scene/service/price_threshold_data.h"


/* Asks the town service for the buy price of subtype 0x10 of item kind 0x17, keeps it and returns it to the script. */
s32 query_scene_item_buy_price(void)
{
    s8 args[4];

    args[1] = ITEM_KIND_BUILDING;
    args[0] = TOWN_BUILDING_HOSPITAL;
    args[2] = 0;
    args[3] = 0;
    return scene_item_price_threshold[0] = town_scene_root->services->get_item_buy_money(args);
}

