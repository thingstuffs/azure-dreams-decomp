#ifndef MODULE_CONTROL_CD_H
#define MODULE_CONTROL_CD_H
#include "common.h"
/* The payload is a parameter block, a callback context or the no-block sentinel. */
extern s32 Control_CD(s32 event_code, void *event_data, void *payload);
#include "engine/cd.h"
#endif
