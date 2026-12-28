#ifndef TOWN_SCENE_RESOURCE_QUEUE_DATA_H
#define TOWN_SCENE_RESOURCE_QUEUE_DATA_H

#include "common.h"
#include "engine/scene/command_words.h"

/* Fifteen resource slots and the append terminator at 0x800CF828. */
extern u8 town_resource_queue[16];

/* Read commands of the files a queued slot number selects. */
extern CdReadCommand *town_resource_descriptors[16];
/* The resource id of each pending request, counted from request 1; the table follows the read commands. */
extern s32 town_request_resource_ids[];
/* The read commands of the resident files, up to a zero. */
extern CdReadCommand *town_resident_read_commands[];
extern CdReadCommand town_character_reusable_resource[];

#endif
