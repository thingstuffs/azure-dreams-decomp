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
    /* UNION: command selects the member: service_cd_command_queue passes sector to CdIntToPos for CdlSetloc, CdlSeekL and
     * CdlReadS and unpacks read for CdlReadN, and update_cd_queue_head_entry copies read when command is CdlReadN.
     * CD_QUEUE_CALLBACK keeps the address of a routine in sector; the parameters then hold the pointer passed to it. */
    union {
        u32 sector;
        CdReadCommand *read;
    } argument;
    CdCommandParameters parameters;
} CdQueueEntry;
extern CdQueueEntry cd_command_records[32];

void update_cd_queue_head_entry(CdQueueEntry *entry);
#endif
