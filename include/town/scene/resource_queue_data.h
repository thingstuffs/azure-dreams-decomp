#ifndef TOWN_SCENE_RESOURCE_QUEUE_DATA_H
#define TOWN_SCENE_RESOURCE_QUEUE_DATA_H

#include "common.h"
#include "engine/scene/command_words.h"

/* Fifteen resource slots and the append terminator at 0x800CF828. */
extern u8 town_resource_queue[16];

/* Read commands of the files a queued slot number selects.  The words after the sixteenth are resource ids. */
extern CdReadCommand *town_resource_descriptors[16];
/* The read commands of the resident files, up to a zero. */
extern CdReadCommand *town_resource_ids[];
extern CdReadCommand town_character_reusable_resource[];

#endif
