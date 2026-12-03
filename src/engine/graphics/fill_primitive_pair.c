#include "engine/menu/entry_words.h"

#include "common.h"
#include "sdk/libgpu_types.h"

/* Retail bytes at assets/54240.bin + 0x140; current ownership reconstruction only. */
s32 primitive_pair_secondary_color = 0x0098B8B8;
s32 primitive_pair_primary_color = 0x00586868;

#include "engine/graphics.h"

/* Fills two line primitives from a coordinate template using their separate colors; returns the next slot. */
void *fill_primitive_pair(PrimitivePairEntry *entry, const RECT *rect)
{
    entry->field4 = primitive_pair_primary_color;
    entry->field1 = 0x48;
    entry->field2 = rect->x;
    entry->field3 = rect->y;
    entry->fieldA = rect->w;
    entry->fieldB = rect->h;

    entry = entry + 1;
    entry->field4 = primitive_pair_secondary_color;
    entry->field1 = 0x48;
    entry->field2 = rect->x;
    entry->field3 = rect->y;
    entry->fieldA = rect->w;
    entry->fieldB = rect->h;
    entry->field0 = 3;

    return entry + 1;
}
