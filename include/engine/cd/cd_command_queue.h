#ifndef ENGINE_CD_CD_COMMAND_QUEUE_H
#define ENGINE_CD_CD_COMMAND_QUEUE_H
#include "common.h"
struct CdQueueEntry;
/* event_code selects what event_data is: a read descriptor for 6 and 0xFE, the completion callback for 0xFF, and a disc
 * sector number for 2, 13, 21 and 27. Code 10 (CdlReset) passes it on unchanged; the other codes do not use it. The
 * payload is a parameter block, a callback context or the no-block sentinel. Returns the entry of the queue that holds
 * the command, or null when none was queued. */
extern struct CdQueueEntry *Control_CD(s32 event_code, void *event_data, void *payload);
#include "engine/cd.h"
#endif
