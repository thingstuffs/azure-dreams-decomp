#ifndef TOWN_SCENE_APPLY_GLOBAL_POINTER_DELTAS_A_G01232_H
#define TOWN_SCENE_APPLY_GLOBAL_POINTER_DELTAS_A_G01232_H
/* Apply global pointer deltas a. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - PR:town/ll34_3e5000_80016000:80017B90. */

#include "common.h"
#include "m2c_compat.h"

extern s32 *D_80017B90;
#include "town/scene/apply_global_delta_record_b_g01233.h"
/* extern */
extern M2C_UNK D_80017BA0;

/* Functions defined in this translation unit. */
void apply_global_pointer_deltas_a(void);
void apply_global_delta_record_a(void);
void apply_global_pointer_deltas_b(void);
void apply_global_pointer_deltas_c(void);

#endif
