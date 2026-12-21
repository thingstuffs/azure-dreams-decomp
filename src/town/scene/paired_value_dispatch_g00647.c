/* Paired value dispatch.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800C3620, PD:town/engine:800D25C0.
 */
#include "town/scene/paired_value_dispatch_g00647.h"
#include "town/scene.h"
#include "town/scene/hooks.h"
#include "engine/object.h"

/* Run setup, assign the retrieved object handler when present, and return -1. */
s32 clear_paired_flags_and_install_handler(void) {
    ObjectNodeHeader *object;

    clear_paired_resident_flags();
    object = allocate_flagged_object_node(0);
    if (object != NULL) {
        object->update_callback = forward_context_value_options;
    }
    return -1;
}

/* Dispatch paired table values according to each entry's kind and record flag. */
void dispatch_paired_table_values(void)
{
    s32 i = 0;
    u8 *table_base;
    u8 entry_kind;
    if (paired_scene_flag_ids[0] != 0) {
        /* BYTES: Reading both arrays through GameState changes register allocation in the flag loop. */
        table_base = (u8 *)0x80010000U;
        do {
            entry_kind = table_base[i * 4 + 0x981];
            if (entry_kind != 0) {
                if (entry_kind == 0x13 && table_base[i * 0x54 + 0xAC4] != 0) {
                    clear_resident_bitmap_bit(paired_scene_flag_ids[i]);
                    set_resident_bitmap_bit(scene_resident_flag_ids[i]);
                } else {
                    set_resident_bitmap_bit(paired_scene_flag_ids[i]);
                    clear_resident_bitmap_bit(scene_resident_flag_ids[i]);
                }
            } else {
                clear_resident_bitmap_bit(paired_scene_flag_ids[i]);
                clear_resident_bitmap_bit(scene_resident_flag_ids[i]);
            }
            i++;
        } while (paired_scene_flag_ids[i] != 0);
    }
}

/* Processes paired array entries until the first array's zero terminator. */
void clear_paired_resident_flags(void) {

    if (paired_scene_flag_ids[0] != 0) {
        s32 entryIndex = 0;

        do {
            clear_resident_bitmap_bit(paired_scene_flag_ids[entryIndex]);
            clear_resident_bitmap_bit(scene_resident_flag_ids[entryIndex]);
            entryIndex++;
        } while (paired_scene_flag_ids[entryIndex] != 0);
    }
}
