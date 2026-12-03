#ifndef TOWN_MAP_TOWN_MAP_ENTRY_PROCESSOR_G00524_H
#define TOWN_MAP_TOWN_MAP_ENTRY_PROCESSOR_G00524_H
/* Town map entry processor shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8008E9D4, CL:town/func_8008EA64, CL:town/func_8008EAB4, CL:town/func_8008EB2C, PD:town/engine:800CFCA8, PD:town/engine:800FC428. */

#include "common.h"
#include "slus/town_map_selection_data.h"
#include "m2c_compat.h"
#include "town/map/range_group_checks_g00652.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

#include "town/map/position.h"
/* extern */
extern u8 town_map_packed_pixels[0x2000];
void upload_pixel_rectangle(s16, s16, s16, s16, const void *);
extern void *town_map_processor[];
extern s32 D_8008C304[];

/* Functions defined in this translation unit. */
void create_town_map_entry_processor(void);

#endif
