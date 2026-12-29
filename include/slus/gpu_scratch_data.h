#ifndef SLUS_GPU_SCRATCH_DATA_H
#define SLUS_GPU_SCRATCH_DATA_H

#include "common.h"

/* Untyped scratch memory: it takes disc payloads, decoded pixels, layout and palette records in turn. The users of the
 * ring check for its end before they take room; other loaders set the write pointer on their own. */
extern void *gpu_scratch_write_pointer;
extern void *gpu_scratch_buffer_base;

#endif
