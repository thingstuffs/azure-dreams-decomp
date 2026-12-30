#ifndef TOWN_PLAYER_EFFECT_COLORED_LINE_MESH_RENDERING_H
#define TOWN_PLAYER_EFFECT_COLORED_LINE_MESH_RENDERING_H

#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "sdk/libgte_matrix.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

/* The mesh queued by queue_random_colored_mesh_lines; the event scale meshes are two of them. */
typedef struct MeshQuadRecord {
    /* 0x00 */ SVECTOR *vertices;
    /* 0x04 */ s16 *quad_indices;
    /* 0x08 */ SVECTOR rotation;
    /* 0x10 */ VECTOR scale;
    /* 0x20 */ u32 *color_masks;
} MeshQuadRecord;

extern VECTOR mesh_transform_translation;
extern void add_position_to_vertex(SVECTOR *components, Fixed1616 increments[3]);

#include "town/event.h"

#endif
