#ifndef TOWN_EVENT_MESH_QUAD_TRANSFORM_G00591_H
#define TOWN_EVENT_MESH_QUAD_TRANSFORM_G00591_H

#include "common.h"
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
    /* 0x08 */ SVECTOR rotation;
    /* 0x10 */ VECTOR scale;
    /* 0x20 */ u32 *color_masks;
} MeshQuadRecord;

extern VECTOR mesh_transform_translation;
extern void add_entity_position_to_menu_vector(SVECTOR *components, Fixed1616 increments[3]);

/* Functions defined in this file. */
#include "town/event.h"

#endif
