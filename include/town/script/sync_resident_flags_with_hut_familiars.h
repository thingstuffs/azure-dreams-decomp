#ifndef TOWN_SCRIPT_SYNC_RESIDENT_FLAGS_WITH_HUT_FAMILIARS_H
#define TOWN_SCRIPT_SYNC_RESIDENT_FLAGS_WITH_HUT_FAMILIARS_H
/* Paired value dispatch shared declarations. */

#include "common.h"
#include "shared/object_node.h"




extern s16 paired_scene_flag_ids[66];
extern s16 scene_resident_flag_ids[66];

#include "engine/object.h"

s32 clear_paired_flags_and_install_handler(void);
void clear_paired_resident_flags(void);

#endif
