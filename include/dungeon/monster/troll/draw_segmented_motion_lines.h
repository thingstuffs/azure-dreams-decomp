#ifndef DUNGEON_MONSTER_TROLL_DRAW_SEGMENTED_MOTION_LINES_H
#define DUNGEON_MONSTER_TROLL_DRAW_SEGMENTED_MOTION_LINES_H
#include "common.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_frame_state.h"

/* Body of the flash lines: draw_segmented_motion_lines draws the vector from the effect's position at twice its size.
 * update_saved_rgb_fade scales the start colour by the remaining ticks; update_stepped_rgb_flash steps it down. */
typedef struct FlashLineBody {
    /* PAD: Bytes 0x03-0x17, 0x1C-0x57 keep the body layout. Nothing uses them after the node is cleared. */
    u8 red;
    u8 green;
    u8 blue;
    u8 pad_03[0x15];
    s16 remaining;
    s16 total_ticks;
    u8 pad_1C[0x3C];
    Fixed1616 vector_x;
    Fixed1616 vector_y;
    Fixed1616 vector_z;
} FlashLineBody;

/* Projection workspace in the scratchpad while the lines are built. */
typedef struct SegmentedLineScratch {
    u8 pad_00[0x24];
    u32 *ordering_table;
    u16 flags;
    u8 pad_2A[0xA];
    VECTOR scale;
    u8 pad_44[0x10];
    MATRIX transform;
    MATRIX rotation;
    u8 pad_94[0x10];
    SVECTOR angles;
    u8 pad_AC[4];
    SVECTOR point[4];
    s32 projection;
    s32 projection_flags;
    u8 pad_D8[0x28];
    s32 depth;
} SegmentedLineScratch;

/* The scratchpad RAM holding SegmentedLineScratch. */
#define SEGMENTED_LINE_SCRATCH ((SegmentedLineScratch *)0x1F800000)

#endif
