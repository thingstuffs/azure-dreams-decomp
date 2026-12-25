#ifndef ENGINE_SCENE_PALETTE_RESOURCE_H
#define ENGINE_SCENE_PALETTE_RESOURCE_H

#include "engine/scene/command_words.h"

extern CdReadCommand *palette_resource_descriptors[100];

/* The CD command consumes the descriptor address. */
extern CdReadCommand scene_texture_data_resource[];
#endif
