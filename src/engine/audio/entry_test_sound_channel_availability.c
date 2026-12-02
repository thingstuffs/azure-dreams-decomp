#include "common.h"
#include "engine/audio.h"
#include "slus.h"

typedef struct {
    s16 v[4];
} S_80032E0C;

extern S_80032E0C effect_voice_stop_bank_ids[];

/* Sends packed codes and region offsets for available lookup entries across 48 slots. */
void stop_flagged_sound_voices(void) {
    S_80032E0C lookup;
    s32 slot, entry_index;
    s32 slot_group, region_offset;
    s16 entry;
    s32 code;

    lookup = effect_voice_stop_bank_ids[0];
    slot = 0;
    do {
        entry_index = 0;
        slot_group = (u32)(slot & 0xFF) >> 4;
        region_offset = ((slot & 0xF) << 10) + 0x1C00;
inner:
        entry = lookup.v[entry_index];
        code = ((entry << 8) & 0xFF00) | slot_group;
        if (entry == 0) {
            code += 0x10;
        }
        if ((test_sound_channel_availability(entry) << 16) != 0) {
            stop_matching_effect_voices(code, region_offset);
        }
        entry_index++;
        if (entry_index < 3) {
            goto inner;
        }
        slot++;
    } while (slot < 0x30);
}
