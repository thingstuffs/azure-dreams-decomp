#ifndef TOWN_SCENE_RESOURCE_REQUEST_DATA_H
#define TOWN_SCENE_RESOURCE_REQUEST_DATA_H

#include "common.h"
#include "engine/scene/command_words.h"

struct SpriteBundle;

/* Pending town sprite bundle request. Zero means idle. After any other load, request 1 runs last. */
extern s32 town_resource_request;

/* The first entry receives the bundle slot the CD resource load returns. */
extern struct SpriteBundle **loaded_town_sprite_bundle_slots[];
extern CdReadCommand town_scene_resource_descriptor;

void town_movie3_call(void);

/* town_resource_request selects the next town monster resource to load. */
enum TownResourceRequest {
    TOWN_LOAD_IDLE = 0, /* Leave the town loader idle */
    TOWN_LOAD_BASE = 1, /* Load the base resource and clear the request */
};

#endif
