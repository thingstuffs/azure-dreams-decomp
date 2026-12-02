#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"

typedef s32 (*Callback)(s8 *);

extern u32 scene_item_price_threshold[];

/* Invoke the current object callback with bytes 0x10, 0x17, 0, 0 and save its result. */
void request_handler_kind_10_17(void)
{
    s8 args[4];

    args[1] = 0x17;
    args[0] = 0x10;
    args[2] = 0;
    args[3] = 0;
    scene_item_price_threshold[0] = ((Callback)*(void **)((s8 *)((void *)(town_scene_root->services)) + 0x50))(args);
}

/* MECHANISM: The four-byte args array yields the 0x20 frame with only $ra saved.
   The nested callback expression preserves the load chain and call-result store.
   gcc 2.7.2-cdk-G0 supplies retail's compiler-split hi/lo emission order. */
