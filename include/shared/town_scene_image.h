#ifndef SHARED_TOWN_SCENE_IMAGE_H
#define SHARED_TOWN_SCENE_IMAGE_H

#include "common.h"
#include "engine/script/opcodes.h"

/* A TOWN scene image is one packed CD read to 0x80016000. The scene loader reads it whole: change_map queues the CD
 * command of the new scene in next_descriptor (a shared one unless the selector is SCENE_PLACE),
 * resource_load_current_optional_descriptor passes it to Control_CD(6), and the CD worker decodes the record as word 0
 * = sector count << 23 | destination, word 1 = disc LBA. Word 0 of every image is set at run time to point at the town
 * resource context (LOADED_SCENE_IMAGE->state); two entry records follow. Each is a short script that calls one routine
 * of the image; the second then goes on with the script that the routine returned in variable 15. */
#define TOWN_SCENE_CALL SCRIPT_BYTES(SCRIPT_OP_NOP_07, SCRIPT_OP_NOP_07, SCRIPT_OP_NOP_07, SCRIPT_OP_CALL_NATIVE)
typedef struct TownSceneEntry {
    /* 0x00 */ u32 call; /* TOWN_SCENE_CALL */
    /* 0x04 */ void (*entry)(void);
    /* 0x08 */ u32 after; /* the script goes on here */
} TownSceneEntry;

/* Load address of a town scene image and of the decoded dungeon menu. Object scripts are given as offsets from it. */
#define LOADED_IMAGE_BASE ((u8 *)0x80016000)

#endif
