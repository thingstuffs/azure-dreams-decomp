#include "town/data.h"
#include "common.h"

#include "town/scene.h"
/* Stores 1 in jacof_house_rescan_requested. */
void scale_record_value_and_add_offset(void) { jacof_house_rescan_requested = 1; }
