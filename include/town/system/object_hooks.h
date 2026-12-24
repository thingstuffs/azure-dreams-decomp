#ifndef INCLUDE_TOWN_SYSTEM_OBJECT_HOOKS_H
#define INCLUDE_TOWN_SYSTEM_OBJECT_HOOKS_H

#include "common.h"

void noop_user_data_object(void);


struct TownObjectRecord;
struct ObjectPosition;
struct SpriteFrameState;
/* Registered code-address alias for run_setup_on_timer_expiry. */

extern void *countdown_object_heading_entries[];
#endif
