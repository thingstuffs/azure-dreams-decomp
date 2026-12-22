#ifndef SLUS_ADDRESS_SLOT_H
#define SLUS_ADDRESS_SLOT_H

#include "common.h"
#include "engine/texture/sprite_part_list.h"

extern SpriteBundle cd_resource_primary_buffer;
extern unsigned char cd_resource_secondary_buffer[0x10];

extern void queue_entity_resource_descriptor_pair(void *a0, void *a1, unsigned short a2); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
extern SpriteBundle *func_80047AB0(SpriteBundle *a0, unsigned short a1, int a2, int a3, void *a4);

#endif
