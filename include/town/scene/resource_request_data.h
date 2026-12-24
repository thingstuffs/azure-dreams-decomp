#ifndef TOWN_SCENE_RESOURCE_REQUEST_DATA_H
#define TOWN_SCENE_RESOURCE_REQUEST_DATA_H

#include "common.h"
#include "engine/scene/command_words.h"

struct SpriteBundle;

/* Request index at 0x800CF874, shared by town and dungeon resource loaders. */
extern s32 town_resource_request;

/* The first entry receives the bundle slot the CD resource load returns. */
extern struct SpriteBundle **loaded_town_resource_attributes[];
extern CdReadCommand town_scene_resource_descriptor;

void town_movie3_call(void);

#endif
