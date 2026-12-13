#ifndef DUNGEON_ACTOR_DEPTH_STRIP_PROJECTION_G00337_H
#define DUNGEON_ACTOR_DEPTH_STRIP_PROJECTION_G00337_H
struct ObjectPosition;
/* Depth strip projection shared declarations. */

#include "common.h"
#include "shared/game_work.h"
#include "sdk/libgte.h"

#include "dungeon/actor/phase_body.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "shared/vector.h"
#include "sdk/libgte_matrix.h"

/* The circular segment drawer fills the four vertices and hands this
 * scratchpad block to the strip projector on each step. */
typedef struct DepthStripScratch {
    u8 pad_00[8];
    s32 texture_u;
    s32 texture_v;
    s32 right;
    s32 bottom;
    u8 pad_18[8];
    u32 *order_tags;
    u8 pad_24[0x4C];
    SVECTOR vertices[4];
    s32 depth_step;
    s32 projection_94;
    u8 pad_98[0x28];
    s32 projection_C0;
    u8 pad_C4[0x2C];
    ScreenPoint16 screen[4];
    u8 pad_100[0x18];
    SpritePartCommand *parts;
} DepthStripScratch;

/* Geometry and colors of the two adjacent textured quads. */
typedef struct S_800AFFB4_2_pre {
    s8 unk_00;
    s8 unk_01;
    s8 unk_02;
    u8 pad_03[0x1];
    s32 unk_04;
    u8 pad_08[0x4];
    s8 unk_0C;
    s8 unk_0D;
    s8 unk_0E;
    u8 pad_0F[0x1];
    s16 unk_10;
    s16 unk_12;
    u8 pad_14[0x4];
    s8 unk_18;
    s8 unk_19;
    s8 unk_1A;
    u8 pad_1B[0x1];
    s32 unk_1C;
    u8 pad_20[0x4];
    s8 unk_24;
    s8 unk_25;
    s8 unk_26;
    u8 pad_27[0x1];
    s16 unk_28;
    s16 unk_2A;
    u8 pad_2C[0x8];
    s8 unk_34;
    s8 unk_35;
    s8 unk_36;
    u8 pad_37[0x1];
    s16 unk_38;
    s16 unk_3A;
    u8 pad_3C[0x4];
    s8 unk_40;
    s8 unk_41;
    s8 unk_42;
    u8 pad_43[0x1];
    s32 unk_44;
    u8 pad_48[0x4];
} S_800AFFB4_2_pre;

/* the near quad of the strip packet: StripPacket.near_quad, at packet_buffer + 4 */
typedef struct S_800AFFB4_2 {
    s8 unk_00;
    s8 unk_01;
    s8 unk_02;
    u8 pad_03[0x1];
    s16 unk_04;
    s16 unk_06;
    u8 pad_08[0x4];
    s8 unk_0C;
    s8 unk_0D;
    s8 unk_0E;
    u8 pad_0F[0x1];
    s32 unk_10;
} S_800AFFB4_2;

/* the far quad of the strip packet: StripPacket.far_quad, at packet_buffer + 0x50 */
typedef struct StripPacket {
    u8 pad_00[0x4];
    S_800AFFB4_2_pre near_quad;
    S_800AFFB4_2 far_quad;
} StripPacket;

/* packet_buffer: the two quads of one strip */
typedef struct StripQuad {
    u8 pad_00[0xC];
    s32 uv0;
    u8 pad_10[0x8];
    /* UNION: project_depth_strips_and_quads initializes uv1 on the current packet as a word and adjusts U in
     * its bytes. */
    union { s32 word; u8 u; } uv1;   /* accessed as both */
    u8 pad_1C[0x8];
    /* UNION: project_depth_strips_and_quads initializes uv2 on the current packet as a halfword and adjusts
     * V in its bytes. */
    union { s16 half; struct { u8 u; u8 v; } b; } uv2;   /* accessed as both */
    u8 pad_26[0xA];
    /* UNION: project_depth_strips_and_quads initializes uv3 on the current packet as a halfword and adjusts
     * U and V in its bytes. */
    union { s16 half; struct { u8 u; u8 v; } b; } uv3;   /* accessed as both */
} StripQuad;

extern s32 func_80065610();
extern void AddPrim();
void SetPolyGT4(void *);

/* Functions defined in this translation unit. */
s32 process_circular_segments(ObjectPhaseBody *shape, struct ObjectPosition *unused, SpriteFrameState *segment);
u8 *project_depth_strips_and_quads(ObjectPhaseBody *origin, SpriteFrameState *unused, DepthStripScratch *scratch, u8 *packet_buffer, s16 texture_arg);

#endif
