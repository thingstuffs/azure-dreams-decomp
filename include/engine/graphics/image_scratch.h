#ifndef ENGINE_GRAPHICS_IMAGE_SCRATCH_H
#define ENGINE_GRAPHICS_IMAGE_SCRATCH_H
#include "common.h"

/* The loader installs a byte buffer. Each decoded rectangle advances
 * the write pointer by two bytes per VRAM word. */
extern u8 *gpu_scratch_write_pointer;
extern u8 *gpu_scratch_buffer_base;
#endif
