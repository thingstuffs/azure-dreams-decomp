#ifndef SLUS_GP_SHARED_8152C_H
#define SLUS_GP_SHARED_8152C_H

#include "common.h"
#include "shared/resource_queue_image_data.h"
#include "engine/texture.h"

/* The fixed input buffer the CD queue fills with a sprite bundle. */
extern SpriteBundle resource_queue_input_buffer;

extern void queue_entity_resource_descriptor_pair(void *a0, void *a1, unsigned short a2); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
extern SpriteBundle *func_80047AB0(SpriteBundle *a0, unsigned short a1, int a2, int a3, void *a4);
extern SpriteBundle *upload_image_tiles(SpriteBundle *object, unsigned short texture_page, int clut_id, int alternate_page, void *image);

#endif
