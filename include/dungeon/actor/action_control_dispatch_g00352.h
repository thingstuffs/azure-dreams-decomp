#ifndef DUNGEON_ACTOR_ACTION_CONTROL_DISPATCH_G00352_H
#define DUNGEON_ACTOR_ACTION_CONTROL_DISPATCH_G00352_H
/* Action control dispatch shared declarations. */

#include "common.h"
#include "shared/runtime_dispatch.h"
#include "slus.h"
#include "dungeon/level/sprite_bundle_data.h"

/* Fixed 0x6000-byte memory-card image: the read/write wrappers use 0xC0 128-byte units, and the checksum
 * covers [0x208,0x6000). The resident reset routine clears the two words at +0x208C/+0x2090. */
typedef struct SaveImage {
    u8 prefix[0x208C];
    s32 pending;
    s32 active;
    u8 suffix[0x3F6C];
} SaveImage;

#include "shared/dungeon_floor.h"
extern u8 level_module_read_descriptor_a[];
#include "engine/cd.h"
extern char level_module_read_descriptor_b[];

/* Functions defined in this file. */
void request_scene_or_reload_level_module_a(void);
void request_ending_scene_or_load_floor_module_b(void);

#endif
