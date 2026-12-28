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
#include "modules/control_cd.h"
#include "sdk/libcd.h"
#include "slus.h"
#include "slus/data.h"
#include "slus/gpu_scratch_data.h"
#include "engine/cd_commands.h"
#include "sdk/libetc.h"

u8 cd_command_read_index = 0;
u8 cd_command_mode_byte = 0;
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

/* Reset the global state fields and initialize the status bytes to 2 and 255. */
void reset_cd_command_retry_state(void) {
    cd_command_status_flags[0] = 2;
    cd_command_phase[0] = CD_PHASE_IDLE;
    cd_driver_prefix[0].unk0 = 0;
    cd_command_read_index = 0;
    cd_command_write_index = 0;
    cd_driver_prefix[0].status = 0;
    cd_driver_prefix[0].read_completion_count = 0;
    cd_verify_read_tail = 0;
    cd_last_requested_location = 0;
    cd_stream_status_latch = 0;
    cd_driver_prefix[0].counter1 = 0;
    cd_driver_prefix[0].counter2 = 0;
}

/* Waits for queue space, fills an entry, advances the write index and returns the entry. */
CdQueueEntry *enqueue_cd_command_record(s16 entry_type, void *entry_value, void *payload)
{
    u8 write_index;
    u8 *queue_index = &cd_command_write_index;
    u8 *wait_index;

    if (((cd_command_write_index + 1) & (CD_QUEUE_LENGTH - 1)) == queue_index[-1]) {
        wait_index = queue_index;
        do {
            service_cd_command_queue();
        } while (((cd_command_write_index + 1) & (CD_QUEUE_LENGTH - 1)) == wait_index[-1]);
    }

    write_index = cd_command_write_index;
    cd_command_records[write_index].command = entry_type;
    cd_command_records[write_index].argument.sector = (u32)entry_value;
    cd_command_records[write_index].parameters.command.stream_flag = 0;
    if ((entry_type & 0xFF) == CD_QUEUE_CALLBACK) {
        /* BYTES: the member named directly changes how the address of the entry is computed. */
        void **argument = &cd_command_records[write_index].parameters.callback_argument;

        *argument = payload;
    } else if ((u32)payload == 1) {
        cd_command_records[write_index].parameters.command.stream_flag = 0xFF;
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

    switch (event_code & 0xFF) {
    case CD_QUEUE_DROPPED:
        return enqueue_cd_command_record(CD_QUEUE_DROPPED, 0, 0);
    case CdlSetloc:
    case CdlReset:
        return enqueue_cd_command_record((u8)event_code, event_data, 0);
    case CD_QUEUE_CALLBACK:
        return enqueue_cd_command_record(CD_QUEUE_CALLBACK, event_data, payload);
    case CdlReadN:
    case 0xFE:
        cd_last_requested_location = ((CdReadCommand *)event_data)->location;
        return enqueue_cd_command_record((u8)event_code, event_data, payload);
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
    u8  sync_status[8];

process_queue:
    driver = &cd_driver_prefix[0];
    driver->flags &= 0xFFFE;

    if (cd_command_read_index != cd_command_write_index) {

        driver->flags |= 1;
        state = cd_command_phase[0];

        if (state == CD_PHASE_IDLE) {
            queue = cd_command_records;
            head_index = cd_command_read_index;
            switch (queue[head_index].command) {
            case CD_QUEUE_DROPPED:
                cd_command_phase[0] = CD_PHASE_IDLE;
                driver->status = 0;
                cd_command_status_flags[0] = 0;
                cd_command_read_index = (head_index + 1) & (CD_QUEUE_LENGTH - 1);
                goto process_queue;

            case CdlNop:
                sync_result = CdSync(1, sync_status);
                if (sync_result == 0)
                    break;
                {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error)
                        cd_inc_retry_counters();
                }
                cd_command_status_flags[0] = 2;
                driver->status = 2;
                cd_command_read_index++;
                break;

            case CdlSetloc:
                sync_result = CdSync(1, sync_status);
                if (sync_result == 0)
                    break;
                {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error)
                        cd_inc_retry_counters();
                }
                cd_command_status_flags[0] = 0;
                driver->status = 0;
                command = &queue[cd_command_read_index];
                CdIntToPos(command->argument.sector, location);
                if (CdControl(CdlSetloc, location, CDBUF) == 0)
                    break;
                cd_command_read_index++;
                break;

            case CdlReadN:
            {
                CdReadCommand *read_info;
                u32 read_word, sector_count;
                u32 *read_buffer;
                sync_result = CdSync(1, sync_status);
                if (sync_result == 0)
                    break;
                {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error)
                        cd_inc_retry_counters();
                }
                cd_command_status_flags[0] = 0;
                driver->status = 0;
                command = &queue[cd_command_read_index];
                read_info = command->argument.read;
                read_word = read_info->sectors_and_destination;
                read_buffer = (u32 *)(read_word & 0x7FFFFF);
                if (read_buffer == 0)
                    read_buffer = gpu_scratch_write_pointer;
                else
                    read_buffer = (u32 *)((read_word & 0x7FFFFF) | 0x80000000);
                sector_count = read_info->sectors_and_destination >> 23;
                if (sector_count == 0) {
                    u8 *state_ptr = &cd_command_phase[0];
                    cd_command_phase[0] = CD_PHASE_IDLE;
                    state_ptr[-3] += 1;
                    break;
                }
                cd_read_tail_word_address = read_buffer + (sector_count << 9) - 1;
                cd_command_mode_byte = 0x80;
                if (CdControl(CdlSetmode, &cd_command_phase[1], 0) == 0)
                    return;
                sync_result = CdSync(1, sync_status);
                if (sync_result != 0) {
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
                sync_result = CdSync(1, sync_status);
                if (sync_result != 0) {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error) {
                        cd_inc_retry_counters();
                        return;
                    }
                }
                if (CdRead(sector_count, read_buffer, 0x80) == 0)
                    return;
                cd_command_phase[0] = CD_PHASE_SENT;
                break;
            }

            case CdlPause:
                sync_result = CdSync(1, sync_status);
                if (sync_result == 0)
                    break;
                {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error)
                        cd_inc_retry_counters();
                }
                cd_command_status_flags[0] = 0;
                driver->status = 0;
                if (CdControl(CdlPause, 0, CDBUF) == 0)
                    break;
                cd_command_phase[0] = CD_PHASE_SENT;
                break;

            case CdlSetfilter:
                sync_result = CdSync(1, sync_status);
                if (sync_result == 0)
                    break;
                {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error)
                        cd_inc_retry_counters();
                }
                cd_command_status_flags[0] = 0;
                driver->status = 0;
                if (CdControl(CdlSetfilter, cd_command_records[cd_command_read_index].parameters.command.parameters, CDBUF) == 0)
                    break;
                cd_command_phase[0] = CD_PHASE_IDLE;
                cd_command_read_index++;
                break;

            case CdlSetmode:
                sync_result = CdSync(1, sync_status);
                if (sync_result == 0)
                    break;
                {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error)
                        cd_inc_retry_counters();
                }
                cd_command_status_flags[0] = 0;
                driver->status = 0;
                if (CdControl(CdlSetmode, cd_command_records[cd_command_read_index].parameters.command.parameters, CDBUF) == 0)
                    break;
                cd_command_phase[0] = CD_PHASE_IDLE;
                cd_command_read_index++;
                break;

            case CdlSeekL:
                sync_result = CdSync(1, sync_status);
                if (sync_result == 0)
                    break;
                {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error)
                        cd_inc_retry_counters();
                }
                cd_command_status_flags[0] = 0;
                driver->status = 0;
                command = &queue[cd_command_read_index];
                CdIntToPos(command->argument.sector, location);
                if (CdControlF(CdlSeekL, location) == 0)
                    break;
                cd_command_phase[0] = CD_PHASE_SENT;
                break;

            case CdlReadS:
                sync_result = CdSync(1, sync_status);
                if (sync_result == 0)
                    break;
                {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error)
                        cd_inc_retry_counters();
                }
                cd_command_status_flags[0] = 0;
                driver->status = 0;
                command = &queue[cd_command_read_index];
                CdIntToPos(command->argument.sector, location);
                retries = 0x10;
                if (CdControl(CdlSetloc, location, 0) == 0)
                    return;
                {
                    int disk_error = CdlDiskError;
                    for (;;) {
                        sync_result = CdSync(1, sync_status);
                        retries--;
                        if (sync_result != 0) {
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
                    if (CdRead2(0xC8) != 0)
                        break;
                    if (--retries == 0) {
                        cd_inc_retry_counters();
                        return;
                    }
                }
                cd_driver_prefix[0].status = 0;
                cd_command_phase[0] = CD_PHASE_SENT;
                break;

            case CdlReset:
                cd_command_status_flags[0] = 0;
                driver->status = 0;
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
                    u8 *state_ptr;
                    s16 idle_state;
                    int old_head;
                    idle_state = CD_PHASE_IDLE;
                    cd_command_phase[0] = idle_state;
                    state_ptr = &cd_command_phase[0];
                    old_head = state_ptr[-3];
                    cd_driver_prefix[0].status = 0;
                    cd_command_status_flags[0] = 0;
                    state_ptr[-3] = (old_head + 1) & (CD_QUEUE_LENGTH - 1);
                    goto process_queue;
                }

            case CdlReadN:
                sync_result = CdSync(1, CDBUF);
                if (sync_result == 0)
                    break;
                {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error) {
                        cd_inc_retry_counters();
                        cd_command_phase[0] = CD_PHASE_IDLE;
                        cd_driver_prefix[0].status = 0;
                        cd_command_status_flags[0] = 0;
                        break;
                    }
                }
                cd_read_sync_result = CdReadSync(1, cd_read_status_bytes);
                if (cd_read_sync_result > 0)
                    break;
                if (cd_read_sync_result == 0) {
                    if (cd_verify_read_tail != 0) {
                        if ((*cd_read_tail_word_address & 0xFFFF0000) == 0x10120000)
                            break;
                        cd_inc_retry_counters();
                        cd_command_status_flags[0] = 0;
                        cd_read_tail_failures++;
                        if ((cd_read_tail_failures & 3) == 3) {
                            CdReset(0);
                            wait_512_vertical_syncs();
                        }
                        cd_command_phase[0] = CD_PHASE_IDLE;
                        break;
                    }
                    {
                        u8 *state_ptr = &cd_command_phase[0];
                        SlusCdDriverPrefix *read_driver = &cd_driver_prefix[0];
                        cd_command_phase[0] = CD_PHASE_IDLE;
                        read_driver->status = 2;
                        state_ptr[-3] += 1;
                        cd_command_status_flags[0] = cd_command_status_flags[0] | 1;
                        read_driver->read_completion_count++;
                        break;
                    }
                }
                if (cd_read_sync_result >= 0)
                    break;
                {
                    cd_inc_retry_counters();
                    cd_command_phase[0] = CD_PHASE_IDLE;
                    cd_driver_prefix[0].status = 0;
                    cd_command_status_flags[0] = 0;
                    break;
                }

            case CdlPause:
                sync_result = CdSync(1, CDBUF);
                if (sync_result == 0)
                    break;
                {
                    int disk_error;
                    disk_error = CdlDiskError;
                    if (sync_result == disk_error) {
                        cd_inc_retry_counters();
                        cd_command_phase[0] = CD_PHASE_IDLE;
                        cd_driver_prefix[0].status = 0;
                        cd_command_status_flags[0] = 0;
                        break;
                    }
                }
                {
                    if (CdControl(CdlNop, 0, CDBUF) == 0)
                        break;
                    if ((cd_command_result.bytes[0] & 0xFD) != 0)
                        break;
                    cd_driver_prefix[0].status = 2;
                    cd_command_phase[0] = CD_PHASE_IDLE;
                    cd_command_read_index++;
                    break;
                }

            case CdlSeekL:
                sync_result = CdSync(1, sync_status);
                if (sync_result == 0)
                    break;
                if (sync_result == CdlDiskError) {
                    cd_inc_retry_counters();
                    cd_command_phase[0] = CD_PHASE_IDLE;
                    cd_driver_prefix[0].status = 0;
                    cd_command_status_flags[0] = 0;
                    break;
                }

                if (CdControl(CdlNop, 0, CDBUF) == 0)
                    break;
                if ((cd_command_result.bytes[0] & 0xFD) != 0)
                    break;
                cd_driver_prefix[0].status = 2;
                cd_command_phase[0] = CD_PHASE_IDLE;
                cd_command_read_index++;
                break;

            case CdlReadS:
                if (CdSync(1, CDBUF) == CdlDiskError) {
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
                if (status & 0x40)
                    break;
                if (status & 0x20) {
                    u8 *status_ptr = &cd_command_status_flags[0];
                    CdQueueEntry *stream_queue;
                    CdQueueEntry *stream_command;
                    s32 stream_head;
                    stream_queue = cd_command_records;
                    cd_command_status_flags[0] = 0;
                    cd_command_phase[0] = CD_PHASE_IDLE;
                    stream_head = status_ptr[-2];
                    stream_command = &stream_queue[stream_head];
                    if (stream_command->parameters.command.stream_flag != 0xFF) {
                        cd_driver_prefix[0].status = 4;
                        cd_stream_status_latch = 1;
                    }
                    status_ptr[-2] += 1;
                    break;
                }
                if (status & 0x80)
                    cd_command_phase[0] = CD_PHASE_IDLE;
                break;

            }
        }
    } else {
        if (CdSync(1, 0) == CdlDiskError) {
            if ((get_previous_cd_command() & 0xFF) == CdlReadS) {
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
    if ((frame_counter_halfword_alias[0] & 0x7FFF) == 0)
        cd_driver_prefix[0].counter1 = 0;
    cd_command_read_index &= CD_QUEUE_LENGTH - 1;
}

/* Returns the previous history entry byte, wrapping the ring index modulo 32. */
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

/* Drop an entry of the queue. A read that is already at the head keeps its place and gets its own copy of the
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

/* Repeat the update sequence while get_cd_command_queue_depth reports pending work. */
void drain_cd_command_queue(void)
{
    while (get_cd_command_queue_depth()) {
        render_cd_wait_animation_on_new_field();
        service_sound_on_vsync_elapsed_change(2);
        service_cd_command_queue();
    }
}

/* Reads and validates the CD location, returning its sector position or zero. */
s32 query_validated_cd_sector_with_retry(void)
{
    u32 saved_loc;
    u8 cd_loc[4];
    u8 sync_result[8]; /* CdSync copies eight result bytes. */
    s32 retries_left;
    s32 sector_pos;
    u8 index_is_zero;
    u8 *recovery_state;

    saved_loc = cd_command_result.first_word;
    cd_command_result.first_word = 0;

    if (CdSync(1, sync_result) != CdlComplete) {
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
    while (CdSync(1, (cd_location_second_byte_alias - 1)) != CdlComplete) {
        if (--retries_left != 0) {
            continue;
        }
        cd_inc_retry_counters();
        if ((get_previous_cd_command() & 0xFF) == CdlReadS) {
            index_is_zero = (recovery_state[-3] == 0);
            cd_command_phase[0] = CD_PHASE_IDLE;
            if (!index_is_zero) {
                cd_command_read_index -= 1;
            } else {
                recovery_state[-3] = CD_QUEUE_LENGTH - 1;
            }
            cd_command_read_index &= CD_QUEUE_LENGTH - 1;
            retries_left = 0x10;
            cd_set_mode_with_retry();
            goto L8003F3A4;
        }
        cd_command_result.first_word = saved_loc;
        retries_left = 0x10;
    }

    cd_loc[0] = cd_command_result.bytes[0];
    cd_loc[1] = cd_location_second_byte_alias[0];
    cd_loc[2] = cd_location_third_byte_alias[0];
    sector_pos = CdPosToInt(cd_loc);

    if (bcd_to_int(cd_command_result.bytes[0]) >= 0x4B) {
        return 0;
    }
    {
        s32 result;

        if (bcd_to_int((*(cd_location_third_byte_alias - 1))) < 0x3C) {
            s32 sector_valid;
            sector_valid = bcd_to_int(cd_location_second_byte_alias[1]) < 0x4B;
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
void sound_set_cd_cue_parameters(int value_0, int value_1, int value_2, int value_3)
{
    s32 *values = cd_cue_parameters;
    values[0] = value_0;
    values[1] = value_1;
    values[2] = value_2;
    values[3] = value_3;
}

/* Returns the disc position as a sector number; the drive is asked for it only when its last command is complete. */
int cd_poll_and_get_sector(void) {
    if (CdSync(1, 0) == CdlComplete) {
        CdControl(CdlGetlocL, 0, cd_sector_position_result);
    }
    return CdPosToInt(cd_sector_position_result);
}

/*
 * Returns the stored CD flags with bit 2 set while retries are pending; otherwise masks the flags
 * to eight bits.
 */
s32 get_cd_status_with_stream_start_bit(void) {
    s32 flags = cd_driver_prefix[0].status;

    if (cd_stream_status_latch != 0) {
        flags |= 4;
    } else {
        flags &= 0xFF;
    }
    return flags;
}

/*
 * cd_command_mode_byte is stored separately. CdControlB takes the address of that byte through
 * cd_command_phase[1] to preserve the placed address calculation.
 */

/* Wait for 512 vertical synchronization intervals. */
void wait_512_vertical_syncs(void) {
    int frames_left;
    for (frames_left = 0x200; frames_left > 0; frames_left--) {
        VSync(0);
    }
}

/* Tries CD mode 0x84 up to 16 times, increments retry counters on failure, then waits. */
void cd_set_mode_with_retry(void) {
    int attempts_left;

    cd_command_mode_byte = 0x84;
    for (attempts_left = 0x10; attempts_left != 0; attempts_left--) {
        if (CdControlB(CdlSetmode, &cd_command_phase[1], 0) != 0) {
            wait_512_vertical_syncs();
            return;
        }
    }
    cd_inc_retry_counters();
    wait_512_vertical_syncs();
}
