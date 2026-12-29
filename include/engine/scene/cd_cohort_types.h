#ifndef SLUS_CD_COHORT_TYPES_H
#define SLUS_CD_COHORT_TYPES_H
#include "engine/scene/cd_state.h"
#include "engine/scene/command_words.h"

/* Observed driver prefix only; no enclosing allocation extent is asserted. */
typedef struct {
    u32 unk0;
    u8 status;
    u8 read_completion_count; /* sector reads that ended well; counted, not read */
    u16 counter1;
    u16 counter2;
    u16 flags;
} SlusCdDriverPrefix;
extern SlusCdDriverPrefix cd_driver_prefix[];

/* The block copy at queue offset 8 includes the last byte checked by
 * the stream completion handler. Callback entries only store a pointer. */
typedef struct CdCommandParameters {
    u8 parameters[15];
    u8 stream_flag;
} CdCommandParameters;

/* One entry of the command queue: a drive command, or one of the private codes of engine/cd_commands.h, with its
 * argument. */
typedef struct CdQueueEntry {
    u8 command;
    /* UNION: enqueue_cd_command_record stores every argument through value, as it gets it; command selects the member that
     * is read: service_cd_command_queue passes sector to CdIntToPos for CdlSetloc, CdlSeekL and CdlReadS and unpacks read
     * for CdlReadN, and cancel_or_buffer_cd_queue_entry copies read when command is CdlReadN. For CD_QUEUE_CALLBACK the
     * service calls callback with the pointer that the parameters hold. */
    union {
        void *value;
        u32 sector;
        CdReadCommand *read;
        void (*callback)(void *);
    } argument;
    /* UNION: command selects the member: the service passes callback_argument to argument.callback for CD_QUEUE_CALLBACK, and
     * reads command.parameters for CdlSetfilter and CdlSetmode and command.stream_flag after CdlReadS. For CdlReadN the
     * first 16 bytes of read_cd_data_and_wait's buffer land in command; nothing reads them there. enqueue_cd_command_record clears
     * stream_flag of every entry, and the callback's pointer does not reach that byte. It is 0 wherever it is read, since
     * CdlReadS is queued without a payload. */
    union {
        CdCommandParameters command;
        void *callback_argument;
    } parameters;
} CdQueueEntry;
#define CD_QUEUE_LENGTH 32
extern CdQueueEntry cd_command_records[CD_QUEUE_LENGTH];

void cancel_or_buffer_cd_queue_entry(CdQueueEntry *entry);
#endif
