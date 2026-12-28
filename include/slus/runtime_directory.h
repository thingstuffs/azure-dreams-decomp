#ifndef SLUS_RUNTIME_DIRECTORY_H
#define SLUS_RUNTIME_DIRECTORY_H

#include "common.h"

struct CdReadCommand;
/* One entry of the runtime resource directory: the read command of a resource, which serves as its key, and its load
 * destination. The directory holds four; in the dungeon only the first is used. */
typedef struct RuntimeResourceEntry {
    struct CdReadCommand *key;
    u32 *images; /* two images of 0x2000 bytes each */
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
