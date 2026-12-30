#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "town/scene/service.h"
#include "town/scene/common/carried_item_list.h"
#include "shared/town_root.h"


/* Pays for the square's sale item from the town money; returns 1, or 0 if the money is short. */
s32 deduct_cost_if_affordable(void) {
    TownResourceContext *context;
    TownServiceTable *costProvider;
    int (*getCost)(struct DungeonItemEntry *);
    u32 requiredAmount;
    TownResourceContext *updatedContext;
    GameState *balanceOwner;
    u32 availableAmount;

    context = town_scene_root;
    costProvider = context->services;
    getCost = costProvider->get_item_buy_money;
    requiredAmount = getCost(&square_scene_sale_item);

    updatedContext = town_scene_root;
    balanceOwner = updatedContext->town_state;
    availableAmount = balanceOwner->town_money;

    if (availableAmount >= requiredAmount) {
        balanceOwner->town_money = availableAmount - requiredAmount;
        return 1;
    }
    return 0;
}
