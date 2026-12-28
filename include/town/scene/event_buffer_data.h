#ifndef TOWN_SCENE_EVENT_BUFFER_DATA_H
#define TOWN_SCENE_EVENT_BUFFER_DATA_H

#include "common.h"

/* Shared byte buffer returned by the town event data accessors. */
extern u8 scene_event_buffer[];
extern u8 scene_default_script[];

struct InputRecord;
extern struct InputRecord mia_scene_exit_map_change_input;
extern char mia_scene_dev_asset_path[];
/* The two entry routines of the scene image that follows this one on the disc. */
void D_80016A90(void);
void D_80016AF0(void);
#endif
