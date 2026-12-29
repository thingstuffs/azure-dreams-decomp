/* The same code as return_zero_fn, linked at another address. */
#include "common.h"
#include "town/scene/hooks.h"

/* Returns zero without reading or changing state. */
s32 return_zero_fn_p(void) {
    return 0;
}
