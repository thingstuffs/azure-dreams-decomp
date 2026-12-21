#include "script_symbols.h"
#include "shared/town_root.h"
#include "town/scene/script_hooks.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/service.h"

extern u8 D_80010000[];

/* Town scene entry: queue requests 0x5C2 and 0x5BF, run the init hook, then invoke the town dispatch table's 0x340 and 0x218 handlers. */
void enter_scene(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    Rec_D_80016000 **root = &((TownResidentPage *)D_80010000)->scene_root;
    TownServiceTable *dispatch;

    set_script_flag_bit(F_sbs11_pad31);
    set_script_flag_bit(F_sbs11_pad28);
    mirror_sbs11_pad32_flag();

    dispatch = (*root)->services;
    dispatch->callback_340(0);

    dispatch = (*root)->services;
    dispatch->change_map(&sbs11_pad29_service_record);
}
