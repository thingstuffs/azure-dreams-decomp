#include "common.h"
#include "town/scene/shop_entry_buffer.h"
#include "town/scene.h"

/* TOWN bank at link delta 0x7FC16000: see src/town/scene/flagged_entry_followup_g00725.c for the module identity.
 * The callee is this bank's mirror of sell_flagged_entries (src/town/system/shop_value_dispatch.c),
 * which takes a pointer to a four-byte-entry list.  Evidence: docs/evidence/r121_rem_escalation.md. */


/* Calls process_flagged_entries_after_header with the scene shop item entries. */
void process_entry_list_mode_1(void) {
    process_flagged_entries_after_header(scene_shop_item_entries);
}
