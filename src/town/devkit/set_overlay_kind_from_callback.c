#include "town/devkit/runtime_callback_owner_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/devkit/mode.h"

/* Sets the overlay kind among the script's variables from the callback result using a copy of the stored word. */
void set_overlay_kind_from_callback(void)
{
    DevkitLookupKey key;
    s32 *overlay_kind;

    key = devkit_kind_lookup_key;
    overlay_kind = (s32 *)(devkit_flag_page_work.image_base + (s32)&script_overlay_kind);
    *overlay_kind = devkit_kind_callback_owner[0]->lookup(&key);
}
