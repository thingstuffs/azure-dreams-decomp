#include "script_symbols.h"
#include "town/scene/event/dispatch_resources.h"
#include "shared/town_pointees.h"
#include "shared/town_root.h"
#include "town/scene/event_state_dispatch_g00731.h"
#include "common.h"
#include "m2c_compat.h"
#include "town/scene/event.h"
#include "town/player/state.h"


#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/data.h"


/* Close the 0x11FC dialogue if it is open, then hand the scene's queued record to the handler slot. */
void restore_pending_town_event(void) {
    void *pending;
    void *new_value;
    Rec_D_80016000 *state;

    if (get_script_flag_mask(Fp_pool_open) == 0) {
        TownResidentPage *page = (TownResidentPage *)0x80010000;
        page->scene_root->services->callback_27C(0);
        page->scene_root->services->callback_2F4(-1, -5);
    }
    reset_town_event_state();
    state = ((TownResidentPage *)D_80010000)->scene_root;
    new_value = &D_80010000[0xD07C];
    state->position->default_script = new_value;
    pending = *(s32 **)((s8 *)state->event_data + (state->entry_index * 8));
    if (pending != NULL) {
        state->position->default_script = pending;
        *(s32 **)((s8 *)state->event_data + (state->entry_index * 8)) = 0;
    }
    *(s32 **)&pending_event_active_sets[0] = &scene_pending_event_reset_data;
}
