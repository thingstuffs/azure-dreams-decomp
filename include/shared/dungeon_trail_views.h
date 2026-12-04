#ifndef SHARED_DUNGEON_TRAIL_VIEWS_H
#define SHARED_DUNGEON_TRAIL_VIEWS_H
#include "common.h"
#include "shared/gpu_packets.h"
#include "dungeon/effect/spell_effect.h"
/* Partial trail-effect and GPU views; offsets and access widths bind to retail. */
/* Spell trail controller at node +0x20, seeded by create_actor_spell_effect.
 * This overlay advances it through launch, travel/emission, hit and cleanup phases. */
typedef struct GroundTrailSpell {
    SpellEffectHeader spell;
    u8 pad_0C[0x44];
    u16 phase_ticks; /* phase/travel countdown in update ticks; travel lasts 12 ticks per tile */
    s16 child_flags; /* child-activity flags; bit 0x8000 postpones controller cleanup for this update */
} GroundTrailSpell;


typedef struct TrailHeightView {
    u8 pad_00[0xA];
    u16 unk_0A;
} TrailHeightView;

/* One transformed point inside caller-owned trail child work.
 * update_flickering_effect_vertices moves these integer coordinates during the final fade. */
typedef struct {
    u16 x; /* integer world X bits of the transformed point */
    u16 y; /* integer world Y bits of the transformed point */
    u16 z; /* integer world height bits of the transformed point */
    u16 pad;
} DungeonVertex;

/* Interior view of the four transformed points in a trail child; no separate allocation.
 * update_flickering_effect_vertices uses it to shift the points during the fade. */
typedef struct {
    u8 pad[0x10];
    DungeonVertex v[4]; /* four transformed integer world-coordinate points, each with an eight-byte stride */
} DungeonVertexBlock;

/* Interior trail-child view used while moving the transformed points after the rise.
 * update_flickering_effect_vertices borrows it from the same GroundTrailParticle work allocation. */
typedef struct {
    u8 pad[0x18];
    DungeonVertexBlock block; /* view whose four world-coordinate points begin at child work +0x28 */
} DungeonFinalView;

typedef struct GroundTrailParticle GroundTrailParticle;

/* Trail particle initialized by the controller and used by both its updater and draw callback. */
struct GroundTrailParticle {
    GroundTrailSpell *parent; /* parent trail-controller work; each child update sets its +0x52 activity bit */
    Fixed1616 x; /* child X in 16.16 world units */
    Fixed1616 y; /* child Y in 16.16 world units */
    Fixed1616 z; /* vertical motion offset in 16.16 units; transform height uses twice its integer half */
    Fixed1616 dx; /* X motion increment per update, in 16.16 world units */
    Fixed1616 dy; /* Y motion increment per update, in 16.16 world units */
    s32 dz; /* vertical-offset increment per update, in 16.16 units; accelerated by 0x1700 */
    s32 initial_dx;
    s32 initial_dy;
    s32 initial_dz;
    u16 vx0; /* vertex 0 X, transformed in place from local offsets to integer world coordinates */
    u16 vy0; /* vertex 0 Y, transformed in place from local offsets to integer world coordinates */
    u16 vr0; /* vertex 0 height, seeded with 0..15 jitter before the in-place transform */
    u16 pad2E;
    u16 vx1; /* vertex 1 X, transformed in place from local offsets to integer world coordinates */
    u16 vy1; /* vertex 1 Y, transformed in place from local offsets to integer world coordinates */
    u16 vr1; /* vertex 1 height, seeded with 0..15 jitter before the in-place transform */
    u16 pad36;
    u16 vx2; /* vertex 2 X, transformed in place from local offsets to integer world coordinates */
    u16 vy2; /* vertex 2 Y, transformed in place from local offsets to integer world coordinates */
    u16 vr2; /* vertex 2 height, seeded with 0..15 jitter before the in-place transform */
    u16 pad3E;
    u16 vx3; /* vertex 3 X, transformed in place from local offsets to integer world coordinates */
    u16 vy3; /* vertex 3 Y, transformed in place from local offsets to integer world coordinates */
    u16 vr3; /* vertex 3 height, seeded with 0..15 jitter before the in-place transform */
    u16 pad46;
    /* UNION: update_flickering_effect_vertices changes the channels in the allocated child.
     * draw_jittered_triangle_trails copies the same child's packed color word. */
    SpriteColor color;
    u16 angle; /* vertex rotation angle, masked to 0..0xFFF each update */
    u16 angle2; /* orbit angle for the sine/cosine position offset; advanced by 0x100 per rising update */
    u16 height; /* terrain height reference resampled beneath the child, in integer world units */
    u16 timer; /* phase countdown in updates; a negative prior value advances the phase */
    s16 aux; /* target/blend control: negative skips the hit pause; positive selects render blend mode 1 */
    s16 state; /* child phase; 0 drifts, phases below 2 rise/transform, 2 fades, 3 retires */
};

/* Twenty-byte flat triangle allocated at the frame packet cursor by draw_jittered_triangle_trails.
 * Each of the four child points produces one jittered screen-space triangle. */
typedef struct TrailTriangle {
    u32 tag; /* DMA chain address/count word */
    s32 color; /* packed RGB/command word copied from the child before primitive setup */
    s16 x0; /* vertex 0 jittered screen X, in pixels */
    s16 y0; /* vertex 0 jittered screen Y, in pixels */
    s16 x1; /* vertex 1 jittered screen X, in pixels */
    s16 y1; /* vertex 1 jittered screen Y, in pixels */
    s16 x2; /* vertex 2 jittered screen X, in pixels */
    s16 y2; /* vertex 2 jittered screen Y, in pixels */
} TrailTriangle;   /* packet1 in func_80024A1C */

/* Depth-indexed view into the current frame ordering table; the renderer borrows the draw context.
 * draw_jittered_triangle_trails offsets the base by depth * 4 before using +0xB0. */
typedef struct TrailOrderEntry {
    u8 pad_00[0xB0];
    u32 tag; /* ordering-table tag at draw context +0xB0 + depth * 4 */
} TrailOrderEntry;   /* entry in func_80024A1C */




#endif
