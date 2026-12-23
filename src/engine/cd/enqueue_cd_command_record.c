#include "common.h"
#include "engine/cd.h"
#include "engine/cd_command_index.h"
#include "engine/scene/cd_cohort_types.h"
#include "slus.h"
#include "engine/cd_commands.h"

/* Waits for queue space, fills an entry, and advances the write index. */
SlusCdQueueEntry *enqueue_cd_command_record(s16 entry_type, s32 entry_value, void *payload)
{
    u8 write_index;
    u8 *queue_index = &cd_command_write_index;
    u8 *wait_index;

    if (((cd_command_write_index + 1) & 0x1F) == queue_index[-1]) {
        wait_index = queue_index;
        do {
            service_cd_command_queue();
        } while (((cd_command_write_index + 1) & 0x1F) == wait_index[-1]);
    }

    write_index = cd_command_write_index;
    cd_command_records[write_index].unk00 = entry_type;
    cd_command_records[write_index].unk04 = entry_value;
    cd_command_records[write_index].unk17 = 0;
    if ((entry_type & 0xFF) == CD_QUEUE_CALLBACK) {
        /* BYTES: a union member in place of the byte array unk08 changes the entry address. */
        *(void **)cd_command_records[write_index].unk08 = payload;
    } else if ((u32)payload == 1) {
        cd_command_records[write_index].unk17 = 0xFF;
    } else if (payload != 0) {
        const CdCommandParameters *parameters = payload;

        *(CdCommandParameters *)cd_command_records[write_index].unk08 = *parameters;
    }
    cd_command_write_index = (cd_command_write_index + 1) & 0x1F;
    return &cd_command_records[write_index];
}
