#include "engine/scene/cd_cohort_types.h"

/* Copy a type 6 ring-head entry's pair to globals and repoint it there, or clear the entry's type. */
void update_cd_queue_head_entry(SlusCdQueueEntry *entry) {
    u32 *address;

    if (entry->unk00 != 6 ||
        entry != &cd_command_records[cd_command_read_index]) {
        entry->unk00 = 0;
        return;
    }
    address = &entry->unk04;
    cd_queue_buffered_argument_word_0 = ((s32 *)*address)[0];
    cd_queue_buffered_argument_word_1 = ((s32 *)*address)[1];
    *address = (u32)&cd_queue_buffered_argument_word_0;
}
