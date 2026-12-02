#ifndef TOWN_PLAYER_CALL_THE_HANDLER_SELECTS_NONZERO_ENTRY_G01123_H
#define TOWN_PLAYER_CALL_THE_HANDLER_SELECTS_NONZERO_ENTRY_G01123_H
struct TownPlayerRecord;
/* call the handler selects nonzero entry g01123. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_80097264, CL:town/func_80097300. */

#include "common.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "records/Rec_D_80082D58.h"

#include "slus/animation_tick_data.h"

/* Functions defined in this translation unit. */
void dispatch_selected_entry_if_nonzero(s32 *entries, struct TownPlayerRecord *record, void *ptr2);

#endif
