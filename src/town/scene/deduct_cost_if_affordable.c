#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "town/scene/service.h"
#include "town/shop/object/lshop_g00008.h"
#include "shared/town_root.h"


/* Deducts the computed cost from the available balance if sufficient funds remain. */
s32 deduct_cost_if_affordable(void) {
    TownResourceContext *context;
    TownServiceTable *costProvider;
    int (*getCost)();
    u32 requiredAmount;
    TownResourceContext *updatedContext;
    GameState *balanceOwner;
    u32 availableAmount;

    context = town_scene_root;
    costProvider = context->services;
    getCost = costProvider->get_item_buy_money;
    requiredAmount = (u32) getCost(&square_scene_service_050_record);

    updatedContext = town_scene_root;
    balanceOwner = updatedContext->town_state;
    availableAmount = balanceOwner->town_money;

    if (availableAmount >= requiredAmount) {
        balanceOwner->town_money = availableAmount - requiredAmount;
        return 1;
    }
    return 0;
}
