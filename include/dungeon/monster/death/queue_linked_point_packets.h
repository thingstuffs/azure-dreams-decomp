#ifndef DUNGEON_OVL_C05084_H
#define DUNGEON_OVL_C05084_H
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/effect/shaded_quad_scratch.h"


/* Builds and queues render packets for a linked list of positioned entries. */

struct ObjectPosition;
struct PointRecord;
s32 queue_linked_point_packets(struct PointRecord *item_data, struct ObjectPosition *coords);
#endif
