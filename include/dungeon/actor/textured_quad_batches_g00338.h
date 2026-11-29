#ifndef DUNGEON_ACTOR_TEXTURED_QUAD_BATCHES_G00338_H
#define DUNGEON_ACTOR_TEXTURED_QUAD_BATCHES_G00338_H
/* Textured quad batches shared declarations. */

#include "common.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/game_work.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgpu.h"
#include "sdk/libgte_matrix.h"

typedef struct S_800B06F0_0 {
    u8 pad_00[0x20];
    u32 *ordering_table; /* the current draw context's depth buckets */
    u8 pad_24[0xC];
    VECTOR scale;
    u8 pad_40[0x30];
    SVECTOR vertices[4];
    s32 depth_cue; /* RotTransPers4 depth-cue output */
    s32 gte_flag; /* RotTransPers4 GTE flag output */
    u8 pad_98[0x20];
    u16 screen_offset_x;
    u16 screen_offset_y;
    u8 pad_BC[0x4];
    union { u32 depth; u32 *bucket; } unk_C0; /* Callback depth, then the resolved bucket. */
    u8 pad_C4[0xC];
    MATRIX transform;
    SpriteScratchScreenPoint projected_vertices[4];
    SVECTOR rotation;
} S_800B06F0_0;

/* scratch in transform_linked_quad_batches */
typedef struct S_800B06F0_2_pre {
    u8 * unk_00;
    u8 pad_04[0x4];
} S_800B06F0_2_pre;

/* the 0x8 bytes before arg0_r in transform_linked_quad_batches, addressed as arg0_r[-1] */
typedef struct S_800B06F0_2 {
    struct DisplayCommand ** unk_00;
    u8 * unk_04;
    u16 unk_08;
} S_800B06F0_2;

/* arg0_r in transform_linked_quad_batches */
typedef struct S_800B06F0_3 {
    u8 pad_00[0x14];
    u16 unk_14;
    u16 unk_16;
    u16 unk_18;
    u16 unk_1A;
    u16 unk_1C;
    u16 unk_1E;
    u16 unk_20;
    u16 unk_22;
} S_800B06F0_3;

/* current in transform_linked_quad_batches */
typedef struct S_800B06F0_5 {
    u8 pad_00[0x8];
    s16 unk_08;
    s16 unk_0A;
    u8 pad_0C[0x4];
    s16 unk_10;
    s16 unk_12;
    u8 pad_14[0x4];
    s16 unk_18;
    s16 unk_1A;
    u8 pad_1C[0x4];
    s16 unk_20;
    s16 unk_22;
} S_800B06F0_5;

/* object in transform_linked_quad_batches */
typedef struct S_800B06F0_6 {
    u8 pad_00[0x8];
    s32 unk_08;
    u8 * unk_0C;
} S_800B06F0_6;

extern s32 PushMatrix();
void PopMatrix(void);
struct MATRIX *ScaleMatrix(void *, void *);
void SetRotMatrix(void *);
void SetTransMatrix(void *);
extern s32 NormalClip();
s32 RotTransPers4(SVECTOR *, SVECTOR *, SVECTOR *, SVECTOR *,
                 s32 *, s32 *, s32 *, s32 *, s32 *, s32 *);
struct MATRIX *RotMatrix(void *, void *);
/* extern */

extern s32 (*quad_batch_callbacks[])(s32, void *, void *);

struct POLY_FT4;

/* Functions defined in this translation unit. */
s32 transform_linked_quad_batches(u8 *initial_batch, s32 initial_dispatch_arg, u8 *initial_params);
void *submit_textured_quad(u32 *ordering_bucket, SpriteFrameState *draw_settings,
                           struct DisplayCommand **texture_cursor, struct POLY_FT4 *packet);

#endif
