#include "town/devkit/runtime_callback_owner_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/devkit/mode.h"

/* Set the overlay work kind from the callback result using a copy of the stored word. */
void set_overlay_kind_from_callback(void)
{
    DevkitLookupKey key;
    OverlayWork *overlay_work;

    key = devkit_kind_lookup_key;
    overlay_work = (OverlayWork *)&devkit_state_block_pointer->flag_bits[(u32)&devkit_state_overlay_work];
    overlay_work->kind = devkit_kind_callback_owner[0]->lookup(&key);
}
