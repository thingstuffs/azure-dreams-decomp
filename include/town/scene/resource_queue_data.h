#ifndef TOWN_SCENE_RESOURCE_QUEUE_DATA_H
#define TOWN_SCENE_RESOURCE_QUEUE_DATA_H

#include "common.h"

/* Fifteen resource slots and the append terminator at 0x800CF828. */
extern u8 town_resource_queue[16];

extern void *town_resource_ids[];
extern u8 town_character_reusable_resource[];

#endif
