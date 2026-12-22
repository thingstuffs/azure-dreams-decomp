#include "common.h"

#include "engine/texture.h"

// Sets bit 15 on 255 consecutive entries or the last 15 entries of each 16-entry group.
void set_palette_stp_bits(u16 *palette, s32 groupCount, s32 contiguousMode)
{
    s32 groupIndex;
    s32 entryIndex;

    entryIndex = 1;
    if (contiguousMode == 0) {
        groupIndex = 0;
        if (groupCount > 0) {
            do {
                palette++;
                for (entryIndex = 1; entryIndex < 0x10; entryIndex++) {
                    *palette |= 0x8000;
                    palette++;
                }
                groupIndex++;
            } while (groupIndex < groupCount);
        }
    } else {
        for (; entryIndex < 0x100; entryIndex++) {
            *palette |= 0x8000;
            palette++;
        }
    }
}
