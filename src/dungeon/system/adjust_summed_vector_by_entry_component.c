#include "common.h"
#include "town/map/surface_queries.h"
#include "dungeon/system.h"



/* Evaluates the summed vector and adjusts nonzero results by the entry's integer second component. */
s16 adjust_summed_vector_by_entry_component(SurfaceQueryOffset *base_vector, s32 entries_addr, s32 entry_index) {
    struct { SurfaceQueryPosition position; s32 work[2]; } combined_vector;
    s32 entry_offset;
    s32 sampled_height;
    s32 second_whole;
    s32 component;
    s32 addend;
    SurfaceQueryOffset *entry;

    entry_offset = entry_index * 0x10;
    entry = entry_offset + entries_addr;
    component = base_vector->x;
    addend = entry->x;
    component += addend;
    combined_vector.position.x.v = component;
    component = base_vector->y;
    addend = entry->y;
    component += addend;
    combined_vector.position.y.v = component;
    component = base_vector->z;
    addend = entry->z;
    component += addend;
    combined_vector.position.z.v = component;
    sampled_height = find_highest_valid_cell_height_at(&combined_vector.position);
    if (((u32)sampled_height << 0x10) == 0) {
        return 0;
    }
    addend = entry->y;
    second_whole = addend >> 16;
    if (addend < 0) {
        addend += 0xFFFF;
        second_whole = addend >> 16;
    }
    return sampled_height - second_whole;
}
