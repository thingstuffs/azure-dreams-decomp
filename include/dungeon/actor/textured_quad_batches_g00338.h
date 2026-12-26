#ifndef DUNGEON_ACTOR_TEXTURED_QUAD_BATCHES_G00338_H
#define DUNGEON_ACTOR_TEXTURED_QUAD_BATCHES_G00338_H
#include "shared/sprite_part_command.h"
/* Textured quad batches shared declarations. */

#include "common.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"

/* Both projection callbacks set the screen origin and depth before the
 * batch renderer replaces the depth with its ordering table bucket. */
typedef struct QuadBatchScratch {
    u8 pad_00[0x20];
    u32 *ordering_table; /* the current draw context's depth buckets */
    u8 pad_24[4];
    SVECTOR position;
    VECTOR scale;
    u8 pad_40[0x30];
    SVECTOR vertices[4];
    s32 depth_cue; /* RotTransPers4 depth-cue output */
    s32 gte_flag; /* RotTransPers4 GTE flag output */
    u8 pad_98[0x20];
    SpriteScratchScreenPoint screen_origin;
    u8 pad_BC[0x4];
    /* UNION: the batch callback stores the depth in the word; transform_linked_quad_batches turns it into the address
     * of the ordering table entry of that depth, and the packet routines take it as that pointer. */
    union {
        u32 word;
        u32 *bucket;
    } order;
    u8 pad_C4[0xC];
    MATRIX transform;
    SpriteLinkedCorner projected_vertices[4]; /* RotTransPers4 outputs */
    SVECTOR rotation;
} QuadBatchScratch;

/* Actor status panels, floating number widgets and sine pulses register this
 * drawer. Each body starts with parallel command and tint lists. */
typedef struct QuadBatch {
    struct DisplayCommand **commands;
    SpriteColor *tints;
    u16 projection_mode;
} QuadBatch;

extern void (*quad_batch_callbacks[2])(ObjectPosition *, SpriteFrameState *, QuadBatchScratch *);

void project_position_to_screen(ObjectPosition *position, SpriteFrameState *sprite, QuadBatchScratch *scratch);
void copy_position_with_z_offset(ObjectPosition *position, SpriteFrameState *sprite, QuadBatchScratch *scratch);

struct POLY_FT4;

/* Functions defined in this file. */
#include "dungeon/actor.h"
#include "sdk/libgpu_packets.h"
void *submit_textured_quad(u32 *ordering_bucket, SpriteFrameState *sprite,
                           struct DisplayCommand **command_cursor, struct POLY_FT4 *packet);

#endif
