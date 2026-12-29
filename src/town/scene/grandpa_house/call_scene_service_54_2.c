#include "common.h"
#include "town/scene/service.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Return the result of the town random-number service with a limit of two. */
s32 get_random_zero_or_one(void) {
    return town_scene_root->services->rand_sn(2);
}
