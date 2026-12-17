#include "common.h"
#include "town/scene/service/selected_building_data.h"
#include "shared/record_ptrs.h"
#include "town/scene/service.h"
#include "town/data.h"
#include "shared/town_root.h"


typedef struct S_func_8065C250_2 {
    u8 pad_00[0x3C];
    void (*unk_3C)(s32 *, s32);
    u8 pad_40[0x8];
    s32 (*unk_48)(s32, s32 *);
} S_func_8065C250_2;

// Calls two callbacks with shared arguments, passing the first callback's result to the second.
void chain_services_48_3c(void) {
    s32 *sharedArguments = scene_service_arguments;
    s32 callbackResult;

    callbackResult = ((S_func_8065C250_2 *)town_scene_root->services)->unk_48(carpenter_selected_building_id,
        sharedArguments);
    ((S_func_8065C250_2 *)town_scene_root->services)->unk_3C(sharedArguments, callbackResult);
}
