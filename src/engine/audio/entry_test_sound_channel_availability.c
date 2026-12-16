#include "common.h"
#include "engine/audio.h"
#include "slus.h"

#include "engine/audio/effect_voice_stop_data.h"

/* Sends packed codes and region offsets for available lookup entries across 48 slots. */
void stop_flagged_sound_voices(void) {
    s16 lookup[4];
    s32 slot, entry_index;
    s32 slot_group, region_offset;
    s16 entry;
    s32 code;

    __builtin_memcpy(lookup, effect_voice_stop_bank_ids, sizeof(lookup));
    slot = 0;
    do {
        entry_index = 0;
        slot_group = (u32)(slot & 0xFF) >> 4;
        region_offset = ((slot & 0xF) << 10) + 0x1C00;
inner:
        entry = lookup[entry_index];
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
