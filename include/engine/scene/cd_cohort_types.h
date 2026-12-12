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

typedef struct SlusCdQueueEntry {
    u8 unk00;
    u32 unk04;
    u8 unk08[15];
    u8 unk17;
} SlusCdQueueEntry;
extern SlusCdQueueEntry cd_command_records[32];

void update_cd_queue_head_entry(SlusCdQueueEntry *entry);
#endif
