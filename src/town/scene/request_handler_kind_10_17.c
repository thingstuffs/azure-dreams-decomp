#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/scene/service/price_threshold_data.h"


/* Invoke the current object callback with bytes 0x10, 0x17, 0, 0; save its result and return it to the calling script. */
s32 request_handler_kind_10_17(void)
{
    s8 args[4];

    args[1] = 0x17;
    args[0] = 0x10;
    args[2] = 0;
    args[3] = 0;
    return scene_item_price_threshold[0] = town_scene_root->services->get_item_buy_money(args);
}

/* MECHANISM: The four-byte args array yields the 0x20 frame with only $ra saved.
   gcc 2.7.2-cdk-G0 supplies retail's compiler-split hi/lo emission order. */
