#ifndef SLUS_GPU_SCRATCH_DATA_H
#define SLUS_GPU_SCRATCH_DATA_H

#include "common.h"

/* Untyped scratch memory: it takes disc payloads, decoded pixels, layout and palette records in turn.
 * The write pointer advances through the buffer and returns to its base when the ring is full. */
extern void *gpu_scratch_write_pointer;
extern void *gpu_scratch_buffer_base;

#endif
