#ifndef SLUS_GP_SHARED_8152C_H
#define SLUS_GP_SHARED_8152C_H

#include "common.h"

extern unsigned char resource_queue_input_buffer[0x10];
#include "shared/resource_queue_image_data.h"

#include "engine/texture.h"

extern void queue_entity_resource_descriptor_pair(void *a0, void *a1, unsigned short a2); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
extern void *func_80047AB0(void *a0, unsigned short a1, int a2, int a3, void *a4);

/* Loads image data by resource ID, uploads its tiles, and returns the global object slot. */


extern unsigned char resource_queue_input_buffer[0x10];

extern void *upload_image_tiles(void *object, unsigned short texture_page, int clut_id, int alternate_page, unsigned short *image);

/* Uploads image tiles from fixed global buffers and stores the result in D_8008152C. */


/* A 16-byte block whose address is passed on; the functions that receive it access its fields. */
extern u8 resource_queue_input_buffer[0x10];


/* Advances the effect state, applies a fixed effect, and publishes the state pointer. */


#endif
