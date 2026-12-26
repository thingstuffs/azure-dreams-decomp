#include "common.h"
#include "town/devkit.h"
#include "frontend/card/server_imports.h"


/* Run the setup sequence with or without a pad driver that shares the port. */
void init_card_services(s32 shared) {
    ChangeClearPAD_8007CB08(0);
    EnterCriticalSection_8007CA38();
    InitCARD2_80408798(shared);
    install_card_bios_patch_804088A0();
    swap_card_bios_patch_80408958();
    ExitCriticalSection_8007CA48();
}
