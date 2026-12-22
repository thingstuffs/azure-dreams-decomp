#ifndef TOWN_SCENE_PAIRED_VALUE_DISPATCH_G00647_H
#define TOWN_SCENE_PAIRED_VALUE_DISPATCH_G00647_H
/* Paired value dispatch shared declarations. */

#include "common.h"
#include "shared/object_node.h"




extern s16 paired_scene_flag_ids[66];
extern s16 scene_resident_flag_ids[66];

#include "engine/object.h"

/* Functions defined in this file. */
s32 clear_paired_flags_and_install_handler(void);
void clear_paired_resident_flags(void);

#endif
