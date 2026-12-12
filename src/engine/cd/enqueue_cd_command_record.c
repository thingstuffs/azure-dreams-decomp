#include "common.h"
#include "engine/cd.h"
#include "engine/cd_command_index.h"
#include "engine/scene/cd_cohort_types.h"
#include "slus.h"

/* Waits for queue space, fills an entry, and advances the write index. */
SlusCdQueueEntry *enqueue_cd_command_record(s16 entry_type, s32 entry_value, void *payload)
{
    u8 write_index;
    s32 sentinel;
    u8 *queue_index;
    u8 *wait_index;
    SlusCdQueueEntry *entries;
    queue_index = (&cd_command_write_index);
    if (((cd_command_write_index + 1) & 0x1F) == queue_index[-1]) {
        wait_index = queue_index;
        do {
            service_cd_command_queue();
        }
        while (((cd_command_write_index + 1) & 0x1F) == wait_index[-1]);
    }

    entries = cd_command_records;
    sentinel = 0xFF;
    write_index = cd_command_write_index;
    entries[write_index].unk00 = (u8) entry_type;
    entries[write_index].unk04 = entry_value;
    entries[write_index].unk17 = 0;
    if ((entry_type & 0xFF) == sentinel) {
        u8 *base = entries->unk08;
        void **value_slot;

        value_slot = (void **)(base + write_index * sizeof(*entries));
        *value_slot = payload;
    }
    else if ((unsigned long)payload == 1) {
        entries[write_index].unk17 = sentinel;
    }
    else if (payload != 0) {
        u8 *base = entries->unk08;
        CdCommandParameters *block_slot;
        const CdCommandParameters *parameters = payload;

        block_slot = (CdCommandParameters *)(base + write_index * sizeof(*entries));
        *block_slot = *parameters;
    }
    cd_command_write_index = (cd_command_write_index + 1) & 0x1F;
    return &cd_command_records[write_index];
}
