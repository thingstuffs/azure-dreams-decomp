#ifndef TOWN_MAP_TEXTURED_RESOURCE_STRIPS_G00571_H
#define TOWN_MAP_TEXTURED_RESOURCE_STRIPS_G00571_H
/* Textured resource strips shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A6420, CL:town/func_800A6A78, PD:town/engine:80100D88, PD:town/engine:80100D8A. */

#include "common.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_effect_views.h"
#include "engine/node.h"
#include "shared/gpu_packets.h"
#include "town/menu/motion.h"
#include "sdk/libgte.h"
#include "town/map/display_offset_data.h"


/* town in emit_bidirectional_angular_segments */

/* arg2_temp in emit_bidirectional_angular_segments */
typedef struct S_800A3B80_2 {
    u8 pad_00[0x1];
    u8 unk_01;
} S_800A3B80_2;

/* global_base in emit_bidirectional_angular_segments */


/* Scratchpad shared by the angular-segment emitter and strip projector.
 * The emitter supplies four 8-byte vertices at +70..+8F and the texture
 * table at +118. The projector reuses +08..+14 for UV work and +F0..+FF
 * for packed screen coordinates. Keep the existing volatile UV read. */
typedef struct TownStripScratch {
    u8 pad_00[0x8];
    s32 unk_08;
    union { s32 n; volatile s32 v; } uv_top;   /* accessed as both */
    s32 uv_right;
    s32 unk_14;
    u8 pad_18[0x8];
    u8 *order_table;
    u8 pad_24[0x4C];
    s16 data70;
    s16 data72;
    u16 vertex0_z;
    u8 pad_76[0x2];
    s16 data78;
    s16 data7A;
    u16 vertex1_z;
    u8 pad_7E[0x2];
    s16 data80;
    s16 data82;
    u16 vertex2_z;
    u8 pad_86[0x2];
    s16 data88;
    s16 data8A;
    u16 vertex3_z;
    u8 pad_8E[0x2];
    s32 unk_90;
    u8 pad_94[0x5C];
    /* UNION: emit_bidirectional_angular_segments supplies the scratchpad. project_visible_textured_strips
     * checks the two halves of unk_F0 and copies the same projection word. */
    union {
        struct { u16 v; } at00;
        struct { s32 v; } at00u;
        struct { u8 pad[0x2]; u16 v; } at02;
    } unk_F0;   /* overlapping accesses */
    /* UNION: emit_bidirectional_angular_segments supplies the scratchpad. project_visible_textured_strips
     * checks the two halves of unk_F4 and copies the same projection word. */
    union {
        struct { u16 v; } at00;
        struct { s32 v; } at00u;
        struct { u8 pad[0x2]; u16 v; } at02;
    } unk_F4;   /* overlapping accesses */
    /* UNION: emit_bidirectional_angular_segments supplies the scratchpad. project_visible_textured_strips
     * checks the two halves of unk_F8 and copies the same projection word. */
    union {
        struct { u16 v; } at00;
        struct { s32 v; } at00u;
        struct { u8 pad[0x2]; u16 v; } at02;
    } unk_F8;   /* overlapping accesses */
    /* UNION: emit_bidirectional_angular_segments supplies the scratchpad. project_visible_textured_strips
     * checks the two halves of unk_FC and copies the same projection word. */
    union {
        struct { u16 v; } at00;
        struct { s32 v; } at00u;
        struct { u8 pad[0x2]; u16 v; } at02;
    } unk_FC;   /* overlapping accesses */
    u8 pad_100[0x18];
    u8 *texture_table;
} TownStripScratch;

/* state in project_visible_textured_strips */
typedef struct S_800A41D8_2 {
    u8 pad_00[0x4];
    s8 unk_04;
    s8 unk_05;
    s8 unk_06;
    u8 pad_07[0x1];
    s32 unk_08;
    s32 uv_0;
    s16 unk_10;
    s16 unk_12;
    s32 uv_1;
    s32 unk_18;
    s16 uv_2;
    u8 pad_1E[2];
    s16 unk_20;
    s16 unk_22;
    s16 uv_3;
    u8 pad_26[6];
    s8 unk_2C;
    u8 pad_2D[0xB];
    s32 unk_38;
    u8 pad_3C[0xC];
    s32 unk_48;
} S_800A41D8_2;

/* prim_buffer bytes in project_visible_textured_strips */

/* arg1 in project_visible_textured_strips */
typedef struct S_800A41D8_7 {
    u8 pad_00[0x4];
    s16 unk_04;
    u16 unk_06;
    u8 unk_08;
    u8 unk_09;
    u8 unk_0A;
    u8 unk_0B;
} S_800A41D8_7;

/* texture_entry in project_visible_textured_strips */
extern s32 func_80065610();
extern void AddPrim();


s32 D_800A3B1C(struct MenuAnimationPhaseObject *, struct ObjectPosition *, struct SpriteFrameState *);
extern s32 town_strip_display_sources[];

extern u16 town_display_offset_y;

/* Functions defined in this translation unit. */
struct MenuAnimationPhaseObject;
struct ObjectPosition;
struct SpriteFrameState;

#endif
