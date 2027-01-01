#include "common.h"
#include "engine/audio/data.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"

/* Fill the selection table, repeating the first payload in the unused slots. */
void build_sequence_pointer_table(AudioSelectionBlock *block, u32 table_index) {
    s32 row = table_index;
    u32 offset = sizeof(AudioSelectionBlock);
    s32 count;
    s32 index;
    SequenceData *(*tables)[16];
    SequenceData **output;
    SequenceData **first;

    count = block->count;
    index = 0;
    row &= 0xFFFF;
    tables = audio_selection_record_pointers;
    output = tables[row];
    first = output;
    for (; index < 16; index++) {
        if (index >= count) {
            *output = *first;
        } else {
            /* BYTES: a cursor, or an offset counted from the first record, changes the registers and the loads of the loop. */
            AudioSelectionRecord *record = (AudioSelectionRecord *)((u8 *)block + offset);
            *output = record->payload;
            offset += sizeof(*record) + record->payload_size;
        }
        output++;
    }
}
