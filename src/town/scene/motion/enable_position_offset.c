#include "town/data.h"
#include "common.h"
#include "shared/town_delta_words.h"
#include "town/scene/motion.h"

/* Stores 1 in vivian_outing_rescan_requested. */
void enable_position_offset(void) { vivian_outing_rescan_requested = 1; }
