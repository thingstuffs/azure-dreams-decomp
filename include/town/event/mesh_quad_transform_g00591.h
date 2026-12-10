#ifndef TOWN_EVENT_MESH_QUAD_TRANSFORM_G00591_H
#define TOWN_EVENT_MESH_QUAD_TRANSFORM_G00591_H
/* inferred-strong mesh_quad_transform_g00591; shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AC7B4, CL:town/func_800AC8E4, CL:town/func_800AC908, CL:town/func_800AC9AC, PD:town/engine:80100D18, PD:town/engine:80100D1C, PD:town/engine:80100D40. */

#include "common.h"
#include "m2c_compat.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "sdk/libgte_matrix.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

/* The mesh queued by transform_and_queue_mesh_quads; the event scale meshes are two of them. */
typedef struct MeshQuadRecord {
    /* 0x00 */ SVECTOR *vertices;
    /* 0x04 */ s16 *quad_indices;
    /* 0x08 */ s16 field8;
    /* 0x0A */ s16 fieldA;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ s32 field10;
    /* 0x14 */ s32 field14;
    /* 0x18 */ s32 field18;
    /* 0x1C */ u8 pad_1C[4];
    /* 0x20 */ u32 *color_masks;
} MeshQuadRecord;

typedef struct S_func_800AC9AC_3 {
    u32 unk_00;
    u32 unk_04;
    u16 unk_08;
    u16 unk_0A;
    u32 unk_0C;
    u16 unk_10;
    u16 unk_12;
    u32 unk_14;
    u16 unk_18;
    u16 unk_1A;
    u32 unk_1C;
    u16 unk_20;
    u16 unk_22;
} S_func_800AC9AC_3;

/* extern */
extern s32 mesh_transform_translation[4];
extern void add_entity_position_to_menu_vector(SVECTOR *components, Fixed1616 increments[3]);

/* Functions defined in this translation unit. */
#include "town/event.h"

#endif
