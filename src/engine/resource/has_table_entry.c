#include "common.h"

#include "engine/resource.h"
#include "engine/resource/speaker_resource.h"

/* Checks whether the indexed table entry has a nonzero first word. */
s32 has_table_entry(s32 speaker_id, s32 entry_index) {
    SpeakerResourceEntry *entry_table;

    if (entry_index < 0 ||
        (entry_table = (SpeakerResourceEntry *)lookup_resource_value(speaker_id), entry_table == 0)) {
        return 0;
    }
    return entry_table[entry_index].data != 0;
}
