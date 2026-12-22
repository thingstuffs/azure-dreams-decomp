#ifndef DUNGEON_OVL_1906F98_H
#define DUNGEON_OVL_1906F98_H
#include "dungeon/effect/sprite/fading_entries.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/game_work.h"
#include "sdk/libc.h"
#include "dungeon/level.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_packets.h"

/* The draw cursor reserves 0x34 bytes for each 0x28-byte packet. */
typedef struct VerticalQuadSlot {
    POLY_FT4 quad;
    u8 pad_28[12];
} VerticalQuadSlot;

typedef struct Row_818E6F98_WorkOutput {
    s32 w[2];
} Row_818E6F98_WorkOutput;

/* Queues a textured quad at the supplied world position. */
ObjectNodeHeader *allocate_list_node(s32, void *);
s32 resolve_record_orientation_or_fallback(void *, void *, void *, s32);
s32 get_spell_range(s16 entry_index);
void unlink_node(void *);
s32 directional_particle_node_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void directional_particle_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_800249DC(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
struct DirectionalEffectWork;
s32 project_linked_vertical_point_quads(struct DirectionalEffectWork *sprite_data,
                                        struct ObjectPosition *position);
#endif
