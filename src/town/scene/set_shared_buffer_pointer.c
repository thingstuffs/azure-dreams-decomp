#include "town/scene/data_access.h"
#include "common.h"
#include "m2c_compat.h"

#include "town/scene.h"
/* Stores D_800176D4 in D_8001778C. */
#include "modules/town_ovl_5ff1d0.h"

void set_shared_buffer_pointer(void) { D_8001778C = D_800176D4; }
