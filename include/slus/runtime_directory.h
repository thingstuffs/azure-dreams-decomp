#ifndef SLUS_RUNTIME_DIRECTORY_H
#define SLUS_RUNTIME_DIRECTORY_H

#include "common.h"

struct CdReadCommand;
/* The read commands of four resources, which serve as their keys, paired with their load destinations; 0x20 bytes on PS1. */
typedef struct RuntimeResourceEntry {
    struct CdReadCommand *key;
    u32 *data; /* two images of 0x2000 bytes each */
} RuntimeResourceEntry;

typedef struct {
    RuntimeResourceEntry entries[4];
} GpTablePrefix;

extern GpTablePrefix runtime_resource_directory;
extern GpTablePrefix runtime_directory_defaults;
/* The alias selects the mode byte of runtime_dispatch_state. */
extern u8 runtime_dispatch_mode_alias[];
extern u32 runtime_single_resource_data[];

#include "engine/resource.h"
#include "slus.h"

#endif
