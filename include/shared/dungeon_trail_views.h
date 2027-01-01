#ifndef SHARED_DUNGEON_TRAIL_VIEWS_H
#define SHARED_DUNGEON_TRAIL_VIEWS_H
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/gpu_packets.h"
#include "dungeon/effect/spell_effect.h"
/* Partial trail-effect and GPU views; offsets and access widths bind to retail. */

/* A point of integer coordinates, used for points of effects, trail histories and the corners of town map tiles. */
typedef struct {
    u16 x; /* integer world X bits of the transformed point */
    u16 y; /* integer world Y bits of the transformed point */
    u16 z; /* integer world height bits of the transformed point */
    u16 pad;
} DungeonVertex;

typedef struct GroundTrailParticle GroundTrailParticle;

/* Trail particle initialized by the controller and used by both its updater and draw callback. */
struct GroundTrailParticle {
    TimedSpellBody *parent; /* parent trail-controller work; each child update sets its +0x52 activity bit */
    Fixed1616 x; /* child X in 16.16 world units */
    Fixed1616 y; /* child Y in 16.16 world units */
    Fixed1616 z; /* vertical motion offset in 16.16 units; transform height uses twice its integer half */
    Fixed1616 dx; /* X motion increment per update, in 16.16 world units */
    Fixed1616 dy; /* Y motion increment per update, in 16.16 world units */
    s32 dz; /* vertical-offset increment per update, in 16.16 units; accelerated by 0x1700 */
    s32 initial_dx;
    s32 initial_dy;
    s32 initial_dz;
    /* The updater seeds four local points with random heights, transforms
     * them in place and shifts their XY coordinates during the fade. */
    SVECTOR vertices[4];
    /* UNION: update_flickering_effect_vertices changes the channels in the allocated child.
     * draw_jittered_triangle_trails copies the same child's packed color word. */
    SpriteColor color;
    u16 angle; /* vertex rotation angle, masked to 0..0xFFF each update */
    s16 orbit_angle; /* orbit angle for the sine/cosine position offset; advanced by 0x100 per rising update */
    u16 height; /* terrain height reference resampled beneath the child, in integer world units */
    s16 timer; /* phase countdown in updates; a negative prior value advances the phase */
    s16 hit_state; /* target/blend control: negative skips the hit pause; positive selects render blend mode 1 */
    s16 motion_phase; /* child phase; 0 drifts, phases below 2 rise/transform, 2 fades, 3 retires */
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
} TrailTriangle;

#endif
