#ifndef SHARED_DUNGEON_EFFECT_VIEWS_H
#define SHARED_DUNGEON_EFFECT_VIEWS_H
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
/* Position consumers use the entity coordinates directly. Sites that read the
 * signed fixed-point integer half as unsigned cast it at the access. */
/* Point payload at node +0x20, initialized by the point spawners and passed
 * to their registered PointRecord renderers. Color +08 is copied into the
 * packet; +32 is a signed brightness/movement/fade counter. The spawn
 * parameter +14 is a signed halfword (a direction index in the 183a800
 * movement callback).
 * Position comes through node->unk_08; flags 0x211 place that cursor at
 * node +0xDC, separate from this payload. */
/* Colored point-effect payload at pooled node +0x20; point spawners allocate it with flags 0x211.
 * func_80024758 and create_random_jitter_child seed its color and motion/fade parameters. */
typedef struct PointRecord {
    /* PAD: Bytes 0x00-0x07, 0x0C-0x13, 0x16-0x31 keep the body layout. In a node whose body is this record, its creator, update
     * and renderer leave them as the node clear does. The creators are spawn_jittered_child_effect, create_random_jitter_child,
     * spawn_rising_effect_under_parent, spawn_jittered_rising_tile_effect, spawn_jittered_point_child, spawn_linked_effect_particle,
     * spawn_lowering_effect_under_parent, spawn_parent_attached_effect, spawn_scattered_point_particle, spawn_jittered_shaded_point
     * and create_jittered_terrain_seeking_point. Two renderers that take this record, build_projected_tile_packets and
     * queue_projected_mesh_points_and_texture_packets, draw nodes with other bodies (ParentReturnEffectBody, DampedFadeBody and
     * SpriteDecayState), and those have members at bytes 0x00-0x07. Seen in runs for spawn_jittered_shaded_point (396
     * bodies: 181 updated and drawn, 93 ended by themselves, 303 evicted) and spawn_rising_effect_under_parent (300 bodies);
     * 68 more calls got no node because the pool was full. The nine other creators and append_linked_shaded_point_packets are
     * read in the source and on the disc, not run. */
    u8 pad_00[8];
    u32 color; /* packed RGB/command word copied to the point tile before channel scaling */
    u8 pad_0C[8];
    s16 direction; /* spawner parameter; used as the direction-table index by advance_scattered_directional_particle */
    u8 pad_16[0x1C];
    s16 brightness; /* brightness/motion/lifetime parameter; point renderers scale by /128 or /256 depending on the callback */
} PointRecord;
/* spawn_jittered_rising_quad installs the countdown callback and the
 * scaled point renderer on this pooled node body. The renderer multiplies
 * each color channel by scale / scale_max. */
typedef struct RisingPointEffectBody {
    /* PAD: Bytes 0x00-0x07, 0x0C-0x13, 0x16-0x31, 0x36-0x47 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x8];
    u32 color;
    u8 pad_0C[0x8];
    s16 direction; /* the slot of PointRecord.direction; the one caller passes 0 and nothing reads it */
    u8 pad_16[0x1C];
    s16 scale;
    s16 scale_max;
    u8 pad_36[0x12];
    s32 height_step;
} RisingPointEffectBody;
/* One point tile (TILE_1) at the frame packet cursor. Projection writes both coordinates together; the color is copied as a
 * word before the renderers set the command byte (0x6A) for a translucent point. A draw-mode packet follows. */
typedef struct PointPacket {
    u32 tag; /* DMA chain address and word count (two command words) */
    SpriteColor color;
    s32 xy;
} PointPacket;


/* Signed lifetime word at +8 of the fading resident effect. */
/* Lifetime slice borrowed from the resident fading effect work.
 * fade_effect_parts decrements it and releases the linked parts on expiry. */

/* Signed word at +8 containing a primitive resource or style selection. */

/* Three copied initialization words in the menu/effect allocation payload. */

/* Signed +A halfword in timed-scale setup; keeps its original 0xC view. */

/* Effect state number and timer; these two halves are not a coordinate pair. */
typedef struct EffectPhaseTimer16 {
    short state;
    short timer;
} EffectPhaseTimer16;

#endif
