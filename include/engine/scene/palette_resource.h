#ifndef ENGINE_SCENE_PALETTE_RESOURCE_H
#define ENGINE_SCENE_PALETTE_RESOURCE_H

#include "engine/scene/command_words.h"

extern CdReadCommand *palette_resource_descriptors[100];

/* What load_scene_texture_and_data reads: a texture, then the code module of the town menus. Each is one descriptor, and
 * the CD command takes its address. */
extern CdReadCommand scene_paired_texture_resource;
extern CdReadCommand scene_texture_data_resource;
#endif
