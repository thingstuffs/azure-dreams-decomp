#include "common.h"

#include "town/scene/motion.h"

/* Sets birth_rescan_requested to 1. */
void request_birth_rescan(void) {
    birth_rescan_requested = 1;
}
