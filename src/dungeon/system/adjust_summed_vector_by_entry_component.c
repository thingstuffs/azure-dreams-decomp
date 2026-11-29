#include "common.h"
#include "town/map/surface_queries.h"
#include "m2c_compat.h"
#include "dungeon/system.h"

/* cfail-repair: tf7-phase1-cache-v3 */

typedef struct S_8008C6B8_0 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
} S_8008C6B8_0;   /* arg0 in adjust_summed_vector_by_entry_component */

typedef struct S_8008C6B8_1 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
} S_8008C6B8_1;

/* Evaluates the summed vector and adjusts nonzero results by the entry's integer second component. */
s16 adjust_summed_vector_by_entry_component(S_8008C6B8_0 *base_vector, s32 entries_addr, s32 entry_index) {
    struct { SurfaceQueryPosition position; s32 work[2]; } combined_vector;
    s32 entry_offset;
    s32 sampled_height;
    s32 second_whole;
    s32 component;
    s32 addend;
    S_8008C6B8_1 *entry;

    entry_offset = entry_index * 0x10;
    entry = entry_offset + entries_addr;
    component = base_vector->unk_00;
    addend = entry->unk_00;
    component += addend;
    combined_vector.position.x.v = component;
    component = base_vector->unk_04;
    addend = entry->unk_04;
    component += addend;
    combined_vector.position.y.v = component;
    component = base_vector->unk_08;
    addend = entry->unk_08;
    component += addend;
    combined_vector.position.z.v = component;
    sampled_height = find_highest_valid_cell_height_at(&combined_vector.position);
    if (((u32)sampled_height << 0x10) == 0) {
        return 0;
    }
    addend = entry->unk_04;
    second_whole = addend >> 16;
    if (addend < 0) {
        addend += 0xFFFF;
        second_whole = addend >> 16;
    }
    return sampled_height - second_whole;
}
