#ifndef SHARED_DUNGEON_PROJECTILE_VIEWS_H
#define SHARED_DUNGEON_PROJECTILE_VIEWS_H
#include "common.h"
#include "sdk/libgpu_packets.h"
#include "shared/entity.h"
#include "shared/sprite_source.h"
/* Partial game-object views jointly observed by projectile producers and callbacks.
 * Offsets and signed/unsigned access forms are retail constraints; sizes are views. */
/* Position and velocity part of pooled projectile/particle nodes, reserved by allocate_list_node.
 * Projectile callbacks add the three velocity words to the 16.16 coordinates each update. */
typedef struct ProjectileMotion {
    u8 pad_00[0x4]; /* world X in signed 16.16 units */
    u8 pad_04[0x4]; /* world Y in signed 16.16 units */
    u8 pad_08[0x4]; /* world height in 16.16 units */
    s32 velocity_x; /* X increment per update, in 16.16 world units */
    s32 velocity_y; /* Y increment per update, in 16.16 world units */
    s32 velocity_z; /* height increment per update, in 16.16 world units */
} ProjectileMotion;

/* Sprite-part view shared by projectile and particle callbacks; allocate_list_node reserves the part.
 * Projectile spawners initialize its source, color, blend mode and scales. */
typedef struct ProjectileSprite {
    void *frame_entry; /* selected sprite-source entry */
    u8 frame_index; /* source entry index; reset to zero when restarting the particle animation */
    u8 frame_ticks; /* animation delay/rate byte; reset alongside the source index */
    u8 pad_06[2];
    s32 unk_08; /* selected command/attachment source word read from source entry +4 */
    s32 color; /* packed little-endian RGB modulation and primitive command byte */
    s16 tpage_abr; /* texture-page blend override; replaces tpage bits 5..6 when nonzero */
    u8 pad_12[2];
    u16 unk_14; /* sprite status/render flags; particle callbacks test animation bits 0x6000 */
    u8 pad_16[6];
    u16 scale_x; /* horizontal sprite scale; 0x1000 = 1.0 */
    u16 scale_y; /* vertical sprite scale; 0x1000 = 1.0 */
    u8 pad_20[4];
    u8 tile_x; /* map column in 64-world-unit tiles */
    u8 tile_y; /* map row in 64-world-unit tiles */
} ProjectileSprite;

/* Caster/target slice of actor work, initialized through the actor constructors.
 * func_80024020 selects the target and stores its tile for the projectile and its particles. */
typedef struct ProjectileActor {
    u8 pad_00[0x2A];
    s16 facing; /* facing angle used for the heading scan; 0x1000 units per turn */
    u8 pad_2C[0x34];
    union { void *p; s32 s; } target; /* target actor work pointer returned by scan_monster_along_heading, or zero */
    u8 pad_64[0x0E];
    s8 target_tile_x; /* target tile column; interpreted as signed when constructing the target position */
    s8 target_tile_y; /* target tile row; interpreted as signed when constructing the target position */
} ProjectileActor;

/* Object-header slice used by actor and projectile producers; allocate_list_node sets the part pointers.
 * Actor/effect constructors install the update callback at +0x10; work begins at node +0x20. */
typedef struct ProjectileObject {
    u8 pad_00[8];
    void *position; /* position/motion part pointer, assigned by the node allocator */
    void *sprite; /* sprite/frame part pointer, assigned by the node allocator */
    void *update_callback; /* object update callback installed by the actor or effect constructor */
} ProjectileObject;

/* Particle work at node +0x20, initialized by func_80024020 after allocate_list_node.
 * update_timed_sprite_effect handles its registration delay, fade and final animation. */
typedef struct ProjectileParticle {
    struct TimedSpriteSpellBody *parent; /* parent projectile work; the child sets bit 0x8000 of its child flag word */
    s16 target_tile_x; /* target tile column; reaching both tile coordinates stops particle motion */
    s16 target_tile_y; /* target tile row; reaching both tile coordinates stops particle motion */
    u8 pad_08[0x40];
    u16 timer; /* update countdown; initially a 0..3 tick registration delay */
    s16 fade_step; /* red fade step/threshold; green and blue use one quarter of this step */
    s16 phase; /* particle phase: 0 delay, 1 fade/shrink, 2 wait for animation completion */
} ProjectileParticle;

/* Completion-flag view of an object header initialized by allocate_list_node.
 * Projectile cleanup sets bit 0x8000 at node +0x1E. */

/* Stack target-position scratch in func_80024020; filled from the selected tile and terrain height. */
typedef struct {
    Fixed1616 x; /* target X in 16.16 units; integer part is tile column * 64 + 32 */
    Fixed1616 y; /* target Y in 16.16 units; integer part is tile row * 64 + 32 */
    Fixed1616 z; /* target height in 16.16 units; terrain result or caster fallback height minus 48 world units */
    s32 rx;
    s32 ry;
    s32 rz;
} ProjectileTargetTransform;


/* Projectile render-work slice within the pooled object; func_800248F8 advances its texture frame. */
typedef struct {
    u8 pad0[0x52];
    s16 frame; /* texture frame index; incremented each draw and wrapped from 12 to 8 */
} RenderRecord;

/* Two-byte flags immediately before particle work, initialized by allocate_list_node.
 * update_timed_sprite_effect addresses this prefix with [-1] on completion. */
#endif
