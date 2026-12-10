/* Threshold counter test and subtraction
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/ll34_581000_80016000:80017FB8, PD:town/ll34_594800_80016000:80019268, PD:town/ll34_5b2000_80016000:80017788.
 * PD:town/ll34_581000_80016000:80017FB8
 * PD:town/ll34_594800_80016000:80019268
 * PD:town/ll34_5b2000_80016000:80017788
 */
#include "town/scene.h"

/* Private declarations retained from the member sources. */
/* Threshold counter test and subtraction */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/ll34_581000_80016000:80017FB8, PD:town/ll34_594800_80016000:80019268, PD:town/ll34_5b2000_80016000:80017788. */

#include "common.h"
#include "m2c_compat.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

extern u32 scene_item_price_threshold;

s32 check_counter_threshold(void) { return town_scene_root->town_state->money >= scene_item_price_threshold; }

void subtract_threshold_from_counter(void) { town_scene_root->town_state->money -= scene_item_price_threshold; }
