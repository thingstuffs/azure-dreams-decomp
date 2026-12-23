#ifndef MODULE_CONTROL_CD_H
#define MODULE_CONTROL_CD_H
#include "common.h"
/* event_code selects what event_data is: a read descriptor for 6 and 0xFE, the completion callback for 0xFF,
 * and a disc sector number for 2, 13, 21 and 27. The other codes do not use it.
 * The payload is a parameter block, a callback context or the no-block sentinel. */
extern s32 Control_CD(s32 event_code, void *event_data, void *payload);
#include "engine/cd.h"
#endif
