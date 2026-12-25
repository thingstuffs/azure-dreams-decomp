#ifndef SLUS_CD_COHORT_TYPES_H
#define SLUS_CD_COHORT_TYPES_H
#include "engine/scene/cd_state.h"

/* Observed driver prefix only; no enclosing allocation extent is asserted. */
typedef struct {
    u32 unk0;
    u8 unk4;
    u8 unk5;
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
    /* As the caller gives it: a sector for CdlSetloc, CdlSeekL and CdlReadS, a CdReadDescriptor for CdlReadN, a routine
     * for CD_QUEUE_CALLBACK (the parameters then hold the pointer passed on to it). */
    void *argument;
    CdCommandParameters parameters;
} CdQueueEntry;
extern CdQueueEntry cd_command_records[32];

void update_cd_queue_head_entry(CdQueueEntry *entry);
#endif
