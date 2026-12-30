#ifndef ENGINE_CD_COMMANDS_H
#define ENGINE_CD_COMMANDS_H

#include "sdk/libcd_commands.h"

/* Control_CD and its queue take a drive command or one of their own codes. No caller queues the first two: the entry
 * of a request that was dropped carries CD_QUEUE_DROPPED. Control_CD takes 0xFE as well, like CdlReadN, but the queue has
 * no case for it and would stand still. */
enum CdQueueCommand {
    CD_QUEUE_DROPPED = 0, /* the queue steps over the entry */
    CD_QUEUE_UNSET_RING = 0xFC, /* StUnSetRing */
    CD_QUEUE_CALLBACK = 0xFF, /* calls the given routine when the queue reaches the entry */
};

#endif
