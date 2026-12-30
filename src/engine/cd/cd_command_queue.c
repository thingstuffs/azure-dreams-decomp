/* CD command queue: records, service routine, retry counters, event results and position. */
#include "engine/scene/cd_cohort_types.h"
#include "common.h"
#include "engine/cd.h"
#include "engine/cd_command_index.h"
#include "engine/graphics.h"
#include "engine/runtime.h"
#include "engine/scene.h"
#include "engine/scene/cd_state.h"
#include "engine/scene/command_words.h"
#include "slus/cue_parameters_data.h"
#include "engine/util.h"
#include "engine/cd/cd_command_queue.h"
#include "sdk/libcd.h"
#include "slus.h"
#include "slus/data.h"
#include "slus/gpu_scratch_data.h"
#include "engine/cd_commands.h"
#include "sdk/libetc.h"

enum { CD_RESULT_BYTES = 8 };
enum { CD_LOCATION_BYTES = 4 };
enum { CD_COMMAND_MASK = 0xFF };
enum { CD_TAIL_HIGH_MASK = 0xFFFF0000 };
enum { CD_RETRY_WINDOW_MASK = 0x7FFF };

u8 cd_command_read_index = 0;
/* cd_command_mode_byte selects the drive mode sent by the queue. */
enum CdCommandMode {
    CD_MODE_INITIAL = 0, /* Initialize the mode byte before the first request programs the drive */
    CD_RECOVERY_MODE = 0x84, /* Send the recovery mode byte before waiting for the drive to settle */
};

u8 cd_command_mode_byte = CD_MODE_INITIAL;
u32 *cd_read_tail_word_address = 0;
SlusCdResult cd_command_result = {0};
u8 cd_verify_read_tail = 0;
u16 cd_read_tail_failures = 0;
u16 cd_stream_status_latch = 0;
s32 cd_read_sync_result = 0;
u32 cd_last_requested_location = 0;
CdReadCommand cd_queue_buffered_read = {0, 0};

/* Set the pointed-to flag. */
void set_byte_one(unsigned char *flag)
{
    *flag = 1;
}

/* cd_command_status_flags records the command queue result. */
enum CdCommandStatus {
    CD_COMMAND_CLEAR = 0, /* No result of a command is stored */
    CD_COMMAND_READ_COMPLETE = 1, /* Mark a successful data read as the queue advances */
    CD_COMMAND_RESET_OR_NOP = 2, /* Report reset or completion of the queue no-op */
};

/* Empties the CD command queue, clears the driver status and retry counters, and marks no command in progress. */
void reset_cd_command_retry_state(void) {
    cd_command_status_flags[0] = CD_COMMAND_RESET_OR_NOP;
    cd_command_phase[0] = CD_PHASE_IDLE;
    cd_driver_prefix[0].unk0 = 0;
    cd_command_read_index = 0;
    cd_command_write_index = 0;
    cd_driver_prefix[0].status = CD_DRIVER_STATUS_CLEAR;
    cd_driver_prefix[0].read_completion_count = 0;
    cd_verify_read_tail = 0;
    cd_last_requested_location = 0;
    cd_stream_status_latch = 0;
    cd_driver_prefix[0].counter1 = 0;
    cd_driver_prefix[0].counter2 = 0;
}

/* CdCommandParameters.stream_flag controls whether ReadS publishes readiness. */
enum CdStreamFlag {
    CD_STREAM_ALLOW_READY = 0, /* Allow a normal stream start to set the ready status and latch */
    CD_STREAM_SUPPRESS_READY = 0xFF, /* Skip the ready status and latch when this marker is present */
};

/* Waits for queue space, fills an entry, advances the write index and returns the entry. */
CdQueueEntry *enqueue_cd_command_record(s16 entry_type, void *entry_value, void *payload)
{
    u8 write_index;
    u8 *write_cursor = &cd_command_write_index;
    u8 *wait_cursor;

    if (((cd_command_write_index + 1) & (CD_QUEUE_LENGTH - 1)) == write_cursor[-1]) {
        wait_cursor = write_cursor;
        do {
            service_cd_command_queue();
        } while (((cd_command_write_index + 1) & (CD_QUEUE_LENGTH - 1)) == wait_cursor[-1]);
    }

    write_index = cd_command_write_index;
    cd_command_records[write_index].command = entry_type;
    cd_command_records[write_index].argument.value = entry_value;
    cd_command_records[write_index].parameters.command.stream_flag = CD_STREAM_ALLOW_READY;
    if ((entry_type & CD_COMMAND_MASK) == CD_QUEUE_CALLBACK) {
        /* BYTES: the member named directly changes how the address of the entry is computed. */
        void **argument = &cd_command_records[write_index].parameters.callback_argument;

        *argument = payload;
    } else if ((u32)payload == 1) {
        cd_command_records[write_index].parameters.command.stream_flag = CD_STREAM_SUPPRESS_READY;
    } else if (payload != 0) {
        const CdCommandParameters *parameters = payload;
        CdCommandParameters *slot = &cd_command_records[write_index].parameters.command;

        *slot = *parameters;
    }
    cd_command_write_index = (cd_command_write_index + 1) & (CD_QUEUE_LENGTH - 1);
    return &cd_command_records[write_index];
}

/* Queues a CD command; a filter command with a location also queues the read. Returns the entry, or 0 if nothing is
 * queued. */
CdQueueEntry *Control_CD(s32 event_code, void *event_data, void *payload)
{
    CdQueueEntry *result;

    switch (event_code & CD_COMMAND_MASK) {
    case CD_QUEUE_DROPPED:
        return enqueue_cd_command_record(CD_QUEUE_DROPPED, 0, 0);
    case CdlSetloc:
    case CdlReset:
        return enqueue_cd_command_record((u8)event_code, event_data, 0);
    case CD_QUEUE_CALLBACK:
        return enqueue_cd_command_record(CD_QUEUE_CALLBACK, event_data, payload);
    case CdlReadN:
    case 0xFE:
    {
        const CdReadCommand *command = event_data;

        cd_last_requested_location = command->location;
        return enqueue_cd_command_record((u8)event_code, event_data, payload);
    }
    case CdlPause:
    case CD_QUEUE_UNSET_RING:
        return enqueue_cd_command_record((u8)event_code, 0, 0);
    case CdlSetfilter:
        cd_stream_status_latch = 0;
        if (event_data == 0) {
            return enqueue_cd_command_record(CdlSetfilter, 0, payload);
        }
        enqueue_cd_command_record(CdlSetfilter, 0, payload);
        enqueue_cd_command_record(CdlSetloc, event_data, 0);
        result = enqueue_cd_command_record(CdlReadS, event_data, 0);
        cd_last_requested_location = (u32)event_data;
        return result;
    case CdlSetmode:
        return enqueue_cd_command_record(CdlSetmode, 0, payload);
    case CdlSeekL:
        enqueue_cd_command_record(CdlSetloc, event_data, 0);
        return enqueue_cd_command_record(CdlSeekL, event_data, 0);
    case CdlReadS:
        return enqueue_cd_command_record(CdlReadS, event_data, 0);
    case CdlNop:
    case CdlForward:
    case CdlStop:
    case CdlMute:
    case CdlDemute:
    case CdlGetparam:
    case CdlGetlocL:
    case CdlGetlocP:
    case 18:
    case CdlGetTN:
    case CdlSeekP:
        /* Known event codes that queue no command. */
        return 0;
    }
    return 0;
}

/* Increment both retry counters, resetting counter1 and initializing the CD when counter1 reaches 0x401. */
void cd_inc_retry_counters(void)
{
    cd_driver_prefix[0].counter2++;
    cd_driver_prefix[0].counter1++;
    if (cd_driver_prefix[0].counter1 >= 0x401) {
        cd_driver_prefix[0].counter1 = 0;
        CdInit();
    }
}

#define CDBUF (cd_command_result.bytes)

/* Queue bytes in address order are read index, write index, status and phase. */
#define CD_QUEUE_HEAD(phase) ((phase)[-3])

/* Used at the start of a command case in the idle switch. */
#define CD_POLL_OR_BREAK(result, buffer) { \
    (result) = CdSync(CD_SYNC_POLL, (buffer)); \
    if ((result) == CdlNoIntr) \
        break; \
    if ((result) == CdlDiskError) \
        cd_inc_retry_counters(); \
}

/* The read buffer stores each data sector as a run of 32-bit words. */
enum CdReadLayout {
    CD_SECTOR_WORD_SHIFT = 9, /* Convert the sector count to words before locating the final word */
};

/* SlusCdDriverPrefix.flags tracks whether the queue has work. */
enum CdDriverFlags {
    CD_DRIVER_QUEUE_BUSY = 1, /* Mark the queue busy while the read and write indexes differ */
    CD_DRIVER_CLEAR_QUEUE_BUSY = 0xFFFE, /* Clear the busy bit before testing the queue again */
};

/* Processes queued CD commands and advances pending reads and drive operations. */
void service_cd_command_queue(void)
{
    SlusCdDriverPrefix *driver;
    CdQueueEntry *queue, *command;
    int state;
    int sync_result, retries;
    u8  status;
    int head_index;
    u8  location[8];
    u8  sync_status[CD_RESULT_BYTES];

process_queue:
    driver = &cd_driver_prefix[0];
    driver->flags &= CD_DRIVER_CLEAR_QUEUE_BUSY;

    if (cd_command_read_index != cd_command_write_index) {

        driver->flags |= CD_DRIVER_QUEUE_BUSY;
        state = cd_command_phase[0];

        if (state == CD_PHASE_IDLE) {
            queue = cd_command_records;
            head_index = cd_command_read_index;
            switch (queue[head_index].command) {
            case CD_QUEUE_DROPPED:
                cd_command_phase[0] = CD_PHASE_IDLE;
                driver->status = CD_DRIVER_STATUS_CLEAR;
                cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                cd_command_read_index = (head_index + 1) & (CD_QUEUE_LENGTH - 1);
                goto process_queue;

            case CdlNop:
                CD_POLL_OR_BREAK(sync_result, sync_status);
                cd_command_status_flags[0] = CD_COMMAND_RESET_OR_NOP;
                driver->status = CD_DRIVER_COMPLETE;
                cd_command_read_index++;
                break;

            case CdlSetloc:
                CD_POLL_OR_BREAK(sync_result, sync_status);
                cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                driver->status = CD_DRIVER_STATUS_CLEAR;
                command = &queue[cd_command_read_index];
                CdIntToPos(command->argument.sector, location);
                if (CdControl(CdlSetloc, location, CDBUF) == 0)
                    break;
                cd_command_read_index++;
                break;

            case CdlReadN:
            {
                CdReadCommand *read_info;
                u32 packed_read_info, sector_count;
                u32 *read_buffer;
                CD_POLL_OR_BREAK(sync_result, sync_status);
                cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                driver->status = CD_DRIVER_STATUS_CLEAR;
                command = &queue[cd_command_read_index];
                read_info = command->argument.read;
                packed_read_info = read_info->sectors_and_destination;
                read_buffer = (u32 *)(packed_read_info & CD_READ_ADDRESS_MASK);
                if (read_buffer == 0)
                    read_buffer = gpu_scratch_write_pointer;
                else
                    read_buffer = (u32 *)((packed_read_info & CD_READ_ADDRESS_MASK) | PSX_KSEG0_BASE);
                sector_count = read_info->sectors_and_destination >> CD_READ_SECTOR_SHIFT;
                if (sector_count == 0) {
                    u8 *phase = cd_command_phase;
                    cd_command_phase[0] = CD_PHASE_IDLE;
                    CD_QUEUE_HEAD(phase)++;
                    break;
                }
                cd_read_tail_word_address = read_buffer + (sector_count << CD_SECTOR_WORD_SHIFT) - 1;
                cd_command_mode_byte = CdlModeSpeed;
                if (CdControl(CdlSetmode, &cd_command_phase[1], 0) == 0)
                    return;
                sync_result = CdSync(CD_SYNC_POLL, sync_status);
                if (sync_result != CdlNoIntr) {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error) {
                        cd_inc_retry_counters();
                        return;
                    }
                }
                CdIntToPos(read_info->location, location);
                if (CdControl(CdlSetloc, location, 0) == 0)
                    return;
                sync_result = CdSync(CD_SYNC_POLL, sync_status);
                if (sync_result != CdlNoIntr) {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error) {
                        cd_inc_retry_counters();
                        return;
                    }
                }
                if (CdRead(sector_count, read_buffer, CdlModeSpeed) == 0)
                    return;
                cd_command_phase[0] = CD_PHASE_SENT;
                break;
            }

            case CdlPause:
                CD_POLL_OR_BREAK(sync_result, sync_status);
                cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                driver->status = CD_DRIVER_STATUS_CLEAR;
                if (CdControl(CdlPause, 0, CDBUF) == 0)
                    break;
                cd_command_phase[0] = CD_PHASE_SENT;
                break;

            case CdlSetfilter:
                CD_POLL_OR_BREAK(sync_result, sync_status);
                cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                driver->status = CD_DRIVER_STATUS_CLEAR;
                if (CdControl(CdlSetfilter, cd_command_records[cd_command_read_index].parameters.command.parameters, CDBUF) == 0)
                    break;
                cd_command_phase[0] = CD_PHASE_IDLE;
                cd_command_read_index++;
                break;

            case CdlSetmode:
                CD_POLL_OR_BREAK(sync_result, sync_status);
                cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                driver->status = CD_DRIVER_STATUS_CLEAR;
                if (CdControl(CdlSetmode, cd_command_records[cd_command_read_index].parameters.command.parameters, CDBUF) == 0)
                    break;
                cd_command_phase[0] = CD_PHASE_IDLE;
                cd_command_read_index++;
                break;

            case CdlSeekL:
                CD_POLL_OR_BREAK(sync_result, sync_status);
                cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                driver->status = CD_DRIVER_STATUS_CLEAR;
                command = &queue[cd_command_read_index];
                CdIntToPos(command->argument.sector, location);
                if (CdControlF(CdlSeekL, location) == 0)
                    break;
                cd_command_phase[0] = CD_PHASE_SENT;
                break;

            case CdlReadS:
                CD_POLL_OR_BREAK(sync_result, sync_status);
                cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                driver->status = CD_DRIVER_STATUS_CLEAR;
                command = &queue[cd_command_read_index];
                CdIntToPos(command->argument.sector, location);
                retries = 0x10;
                if (CdControl(CdlSetloc, location, 0) == 0)
                    return;
                {
                    int disk_error = CdlDiskError;
                    for (;;) {
                        sync_result = CdSync(CD_SYNC_POLL, sync_status);
                        retries--;
                        if (sync_result != CdlNoIntr) {
                            retries = 0x10;
                            if (sync_result != disk_error)
                                break;
                            cd_inc_retry_counters();
                            return;
                        }
                        if (retries == 0) {
                            cd_inc_retry_counters();
                            return;
                        }
                    }
                }
                for (;;) {
                    if (CdRead2(CD_MODE_XA_FILTERED_DOUBLE) != 0)
                        break;
                    if (--retries == 0) {
                        cd_inc_retry_counters();
                        return;
                    }
                }
                cd_driver_prefix[0].status = CD_DRIVER_STATUS_CLEAR;
                cd_command_phase[0] = CD_PHASE_SENT;
                break;

            case CdlReset:
                cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                driver->status = CD_DRIVER_STATUS_CLEAR;
                retries = 0x10;
                for (;;) {
                    if (CdReset(0) != 0)
                        break;
                    if (--retries == 0) {
                        cd_inc_retry_counters();
                        return;
                    }
                }
                cd_command_phase[0] = CD_PHASE_IDLE;
                cd_command_read_index++;
                break;

            case CD_QUEUE_CALLBACK: {
                /* BYTES: the member named directly changes how the address of the entry is computed. */
                void **argument = &cd_command_records[cd_command_read_index].parameters.callback_argument;

                queue[head_index].argument.callback(*argument);
                cd_command_read_index++;
                break;
            }

            case CD_QUEUE_UNSET_RING:
                StUnSetRing();
                cd_command_read_index++;
                break;

            /* Control_CD queues none of these. */
            case CdlForward:
            case CdlStop:
            case CdlMute:
            case CdlDemute:
            case CdlGetlocL:
            case CdlSeekP:
            default:
                break;
            }
        } else if (state == CD_PHASE_SENT) {
            u32 opcode;
            opcode = cd_command_records[cd_command_read_index].command;
            switch (opcode) {
            case CD_QUEUE_DROPPED:
                {
                    u8 *phase_base_for_head;
                    s16 idle_state;
                    int old_head;
                    idle_state = CD_PHASE_IDLE;
                    cd_command_phase[0] = idle_state;
                    phase_base_for_head = cd_command_phase;
                    old_head = CD_QUEUE_HEAD(phase_base_for_head);
                    cd_driver_prefix[0].status = CD_DRIVER_STATUS_CLEAR;
                    cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                    CD_QUEUE_HEAD(phase_base_for_head) = (old_head + 1) & (CD_QUEUE_LENGTH - 1);
                    goto process_queue;
                }

            case CdlReadN:
                sync_result = CdSync(CD_SYNC_POLL, CDBUF);
                if (sync_result == 0)
                    break;
                {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error) {
                        cd_inc_retry_counters();
                        cd_command_phase[0] = CD_PHASE_IDLE;
                        cd_driver_prefix[0].status = CD_DRIVER_STATUS_CLEAR;
                        cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                        break;
                    }
                }
                cd_read_sync_result = CdReadSync(CD_SYNC_POLL, cd_read_status_bytes);
                if (cd_read_sync_result > 0)
                    break;
                if (cd_read_sync_result == 0) {
                    if (cd_verify_read_tail != 0) {
                        if ((*cd_read_tail_word_address & CD_TAIL_HIGH_MASK) == 0x10120000)
                            break;
                        cd_inc_retry_counters();
                        cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                        cd_read_tail_failures++;
                        if ((cd_read_tail_failures & 3) == 3) {
                            CdReset(0);
                            wait_512_vertical_syncs();
                        }
                        cd_command_phase[0] = CD_PHASE_IDLE;
                        break;
                    }
                    {
                        u8 *phase = cd_command_phase;
                        SlusCdDriverPrefix *read_driver = &cd_driver_prefix[0];
                        cd_command_phase[0] = CD_PHASE_IDLE;
                        read_driver->status = CD_DRIVER_COMPLETE;
                        CD_QUEUE_HEAD(phase)++;
                        cd_command_status_flags[0] |= CD_COMMAND_READ_COMPLETE;
                        read_driver->read_completion_count++;
                        break;
                    }
                }
                if (cd_read_sync_result < 0) {
                    cd_inc_retry_counters();
                    cd_command_phase[0] = CD_PHASE_IDLE;
                    cd_driver_prefix[0].status = CD_DRIVER_STATUS_CLEAR;
                    cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                }
                break;

            case CdlPause:
                sync_result = CdSync(CD_SYNC_POLL, CDBUF);
                if (sync_result == 0)
                    break;
                {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error) {
                        cd_inc_retry_counters();
                        cd_command_phase[0] = CD_PHASE_IDLE;
                        cd_driver_prefix[0].status = CD_DRIVER_STATUS_CLEAR;
                        cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                        break;
                    }
                }
                {
                    if (CdControl(CdlNop, 0, CDBUF) == 0)
                        break;
                    if ((cd_command_result.bytes[0] & CD_STATUS_EXCEPT_MOTOR) != 0)
                        break;
                    cd_driver_prefix[0].status = CD_DRIVER_COMPLETE;
                    cd_command_phase[0] = CD_PHASE_IDLE;
                    cd_command_read_index++;
                    break;
                }

            case CdlSeekL:
                sync_result = CdSync(CD_SYNC_POLL, sync_status);
                if (sync_result == 0)
                    break;
                if (sync_result == CdlDiskError) {
                    cd_inc_retry_counters();
                    cd_command_phase[0] = CD_PHASE_IDLE;
                    cd_driver_prefix[0].status = CD_DRIVER_STATUS_CLEAR;
                    cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                    break;
                }

                if (CdControl(CdlNop, 0, CDBUF) == 0)
                    break;
                if ((cd_command_result.bytes[0] & CD_STATUS_EXCEPT_MOTOR) != 0)
                    break;
                cd_driver_prefix[0].status = CD_DRIVER_COMPLETE;
                cd_command_phase[0] = CD_PHASE_IDLE;
                cd_command_read_index++;
                break;

            case CdlReadS:
                if (CdSync(CD_SYNC_POLL, CDBUF) == CdlDiskError) {
                    cd_command_phase[0] = CD_PHASE_IDLE;
                    break;
                }
                retries = 0x10;
                for (;;) {
                    if (CdControl(CdlNop, 0, CDBUF) != 0)
                        break;
                    if (--retries == 0) {
                        cd_inc_retry_counters();
                        cd_command_phase[0] = CD_PHASE_IDLE;
                        return;
                    }
                }
                status = cd_command_result.bytes[0];
                if (status & CD_STATUS_SEEK)
                    break;
                if (status & CD_STATUS_READ) {
                    /* The write index separates the read index from the status byte. */
                    enum { READ_INDEX_FROM_STATUS = -2 };
                    u8 *status_base_for_head = cd_command_status_flags;
                    CdQueueEntry *entries = cd_command_records;
                    s32 head;

                    cd_command_status_flags[0] = CD_COMMAND_CLEAR;
                    cd_command_phase[0] = CD_PHASE_IDLE;
                    head = status_base_for_head[READ_INDEX_FROM_STATUS];
                    if (entries[head].parameters.command.stream_flag != CD_STREAM_SUPPRESS_READY) {
                        cd_driver_prefix[0].status = CD_DRIVER_STREAM_READY;
                        cd_stream_status_latch = 1;
                    }
                    status_base_for_head[READ_INDEX_FROM_STATUS]++;
                    break;
                }
                if (status & CD_STATUS_PLAY)
                    cd_command_phase[0] = CD_PHASE_IDLE;
                break;

            }
        }
    } else {
        if (CdSync(CD_SYNC_POLL, 0) == CdlDiskError) {
            if ((get_previous_cd_command() & CD_COMMAND_MASK) == CdlReadS) {
                cd_command_phase[0] = CD_PHASE_IDLE;
                if (cd_command_read_index != 0)
                    cd_command_read_index--;
                else
                    cd_command_read_index = CD_QUEUE_LENGTH - 1;
                cd_set_mode_with_retry();
            } else {
                CdControl(CdlNop, 0, 0);
            }
        }
    }

finish:
    if ((frame_counter_halfword_alias[0] & CD_RETRY_WINDOW_MASK) == 0)
        cd_driver_prefix[0].counter1 = 0;
    cd_command_read_index &= CD_QUEUE_LENGTH - 1;
}

/* Returns the command in the queue slot before the read index, wrapping at 32. */
u8 get_previous_cd_command(void) {
    return cd_command_records[(cd_command_read_index + CD_QUEUE_LENGTH - 1) & (CD_QUEUE_LENGTH - 1)].command;
}

/* Returns the difference between adjacent byte indices with wraparound at 32. */
s32 get_cd_command_queue_depth(void)
{
    u8 *index_ptr = &cd_command_write_index;
    u32 current_index = cd_command_write_index;

    if (index_ptr[0] < index_ptr[-1]) {
        current_index += CD_QUEUE_LENGTH;
    }

    return current_index - index_ptr[-1];
}

/* Drop an entry of the queue. A CdlReadN that is already at the head keeps its place and gets its own copy of the
 * descriptor, so that the caller's may go. */
void cancel_or_buffer_cd_queue_entry(CdQueueEntry *entry) {
    if (entry->command != CdlReadN ||
        entry != &cd_command_records[cd_command_read_index]) {
        entry->command = CD_QUEUE_DROPPED;
        return;
    }
    cd_queue_buffered_read.sectors_and_destination = entry->argument.read->sectors_and_destination;
    cd_queue_buffered_read.location = entry->argument.read->location;
    entry->argument.read = &cd_queue_buffered_read;
}

/* Keeps the wait animation and sound running while servicing the CD queue until it empties. */
void drain_cd_command_queue(void)
{
    while (get_cd_command_queue_depth()) {
        render_cd_wait_animation_on_new_field();
        service_sound_on_vsync_elapsed_change(SOUND_VSYNC_WIDE_ID);
        service_cd_command_queue();
    }
}

/* These exclusive bounds validate the decoded CdlLOC time fields. */
enum CdLocationLimit {
    CD_SECONDS_PER_MINUTE = 0x3C, /* Reject seconds outside a minute in the reported disc position */
    CD_MINUTE_LIMIT = 0x4B, /* Reject a reported minute at or beyond the disc time limit */
    CD_SECTORS_PER_SECOND = 0x4B, /* Reject a sector index outside the current second */
};

/* This byte offset locates the queue read index relative to cd_command_phase. */
enum CdPhaseOffset {
    CD_READ_INDEX_FROM_PHASE = -3, /* Access the read index three bytes before the command phase */
};

/* Reads and validates the CD location, returning its sector position or zero. */
s32 query_validated_cd_sector_with_retry(void)
{
    u32 saved_command_result;
    u8 cd_loc[CD_LOCATION_BYTES];
    u8 sync_result[CD_RESULT_BYTES]; /* CdSync copies eight result bytes. */
    s32 retries_left;
    s32 sector_pos;
    u8 index_is_zero;
    u8 *recovery_state;

    saved_command_result = cd_command_result.first_word;
    cd_command_result.first_word = 0;

    if (CdSync(CD_SYNC_POLL, sync_result) != CdlComplete) {
        return 0;
    }

    retries_left = 0x10;

L8003F3A4:
    for (;;) {
        if (CdControl(CdlGetlocL, 0, (cd_location_second_byte_alias - 1)) == 1) {
            break;
        }
        if (--retries_left == 0) {
            cd_inc_retry_counters();
            retries_left = 0x10;
            cd_set_mode_with_retry();
        }
    }

    retries_left = 0x10;
    recovery_state = cd_command_phase;
    while (CdSync(CD_SYNC_POLL, (cd_location_second_byte_alias - 1)) != CdlComplete) {
        if (--retries_left != 0) {
            continue;
        }
        cd_inc_retry_counters();
        if ((get_previous_cd_command() & CD_COMMAND_MASK) == CdlReadS) {
            index_is_zero = (recovery_state[CD_READ_INDEX_FROM_PHASE] == 0);
            cd_command_phase[0] = CD_PHASE_IDLE;
            if (!index_is_zero) {
                cd_command_read_index -= 1;
            } else {
                recovery_state[CD_READ_INDEX_FROM_PHASE] = CD_QUEUE_LENGTH - 1;
            }
            cd_command_read_index &= CD_QUEUE_LENGTH - 1;
            retries_left = 0x10;
            cd_set_mode_with_retry();
            goto L8003F3A4;
        }
        cd_command_result.first_word = saved_command_result;
        retries_left = 0x10;
    }

    cd_loc[0] = cd_command_result.bytes[0];
    cd_loc[1] = cd_location_second_byte_alias[0];
    cd_loc[2] = cd_location_third_byte_alias[0];
    sector_pos = CdPosToInt(cd_loc);

    if (bcd_to_int(cd_command_result.bytes[0]) >= CD_MINUTE_LIMIT) {
        return 0;
    }
    {
        s32 result;

        if (bcd_to_int((*(cd_location_third_byte_alias - 1))) < CD_SECONDS_PER_MINUTE) {
            s32 sector_valid;
            sector_valid = bcd_to_int(cd_location_second_byte_alias[1]) < CD_SECTORS_PER_SECOND;
            result = 0;
            if (!sector_valid) {
                return result;
            }
            if (sector_pos > 0) {
                return sector_pos;
            }
        }
        result = 0;
        return result;
    }
}

/* Return the supplied value. */
int identity_int(int value)
{
    return value;
}

/* Return the four words that sound_set_cd_cue_parameters has set. */
int *read_sound_stream_cue_pointer(void) {
    return cd_cue_parameters;
}

/* Copies the four supplied words into cd_cue_parameters in order. */
void sound_set_cd_cue_parameters(int attenuation_mode, int base_sector, int channel_and_from, int file_and_to)
{
    s32 *cue = cd_cue_parameters;
    cue[CD_CUE_ATTENUATION] = attenuation_mode;
    cue[CD_CUE_BASE_SECTOR] = base_sector;
    cue[CD_CUE_CHANNEL_AND_START] = channel_and_from;
    cue[CD_CUE_FILE_AND_END] = file_and_to;
}

/* Returns the disc position as a sector number; the drive is asked for it only when its last command is complete. */
int cd_poll_and_get_sector(void) {
    if (CdSync(CD_SYNC_POLL, 0) == CdlComplete) {
        CdControl(CdlGetlocL, 0, cd_sector_position_result);
    }
    return CdPosToInt(cd_sector_position_result);
}

/* Returns the CD status flags, with bit 2 set from the start of a stream read until the next filter change or reset;
 * without it the stored flags are cut to eight bits. */
s32 get_cd_status_with_stream_start_bit(void) {
    s32 flags = cd_driver_prefix[0].status;

    if (cd_stream_status_latch != 0) {
        flags |= CD_DRIVER_STREAM_READY;
    } else {
        flags &= 0xFF;
    }
    return flags;
}

/* Wait for 512 vertical synchronization intervals. */
void wait_512_vertical_syncs(void) {
    int frames_left;
    for (frames_left = 0x200; frames_left > 0; frames_left--) {
        VSync(VSYNC_WAIT_NEXT);
    }
}

/* Tries CD mode 0x84 up to 16 times, increments retry counters on failure, then waits. */
void cd_set_mode_with_retry(void) {
    int attempts_left;

    cd_command_mode_byte = CD_RECOVERY_MODE;
    for (attempts_left = 0x10; attempts_left != 0; attempts_left--) {
        /* &cd_command_phase[1] is the address of cd_command_mode_byte; this form keeps the address calculation of the
         * original. */
        if (CdControlB(CdlSetmode, &cd_command_phase[1], 0) != 0) {
            wait_512_vertical_syncs();
            return;
        }
    }
    cd_inc_retry_counters();
    wait_512_vertical_syncs();
}
