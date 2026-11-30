#include "common.h"
#include "m2c_compat.h"

extern u8 D_8001766C[];
/* Returns the current value of D_8001766C. */
#include "town/scene/entry_requests.h"

void *dispatch_entry_by_799_flag(void) { return D_8001766C; }
