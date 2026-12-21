#ifndef SLUS_RUNTIME_DIRECTORY_H
#define SLUS_RUNTIME_DIRECTORY_H

#include "common.h"

/* Four resource keys paired with their load destinations; 0x20 bytes on PS1. */
typedef struct RuntimeResourceEntry {
    void *key;
    u8 *data;
} RuntimeResourceEntry;

typedef struct {
    RuntimeResourceEntry entries[4];
} GpTablePrefix;

extern GpTablePrefix runtime_resource_directory;
extern GpTablePrefix runtime_directory_defaults;
/* The alias selects the mode byte of runtime_dispatch_state. */
extern u8 runtime_dispatch_mode_alias[];
extern u8 runtime_single_resource_data[];

#include "engine/resource.h"
#include "slus.h"

#endif
