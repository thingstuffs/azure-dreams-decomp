#ifndef DUNGEON_SPELL_NOARISE_H
#define DUNGEON_SPELL_NOARISE_H
struct ObjectPosition;
struct SpriteFrameState;
#include "shared/dungeon_trail_views.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "dungeon/effect/spell_effect.h"

/* The points of FivePointProjectionBody and the quads between them. */
enum NoariseStripSize {
    NOARISE_QUAD_COUNT = 4, /* Draw four textured quads between consecutive projected points of each visible strip */
    NOARISE_POINT_COUNT = 5, /* Build and project five points per strip and average their depths for ordering */
};

/* The two projectile paths animate or fade a strip of five world points. */
typedef struct JitteringFivePointEffect {
    FadingProjectileSpellBody *owner;
    DungeonVertex points[NOARISE_POINT_COUNT];
    u8 pad2C[8];
    /* the tint; it fades to black (one callback tests its red part, the other counts ticks) */
    SpriteColor color;
    s16 tex_u;
    s16 tex_v;
    s16 tex_width;
    s16 tex_height;
    s16 tpage;
    s16 clut;
    s16 z_step;
    s16 width_divisor;
    u16 delay_or_frame;
    s16 strip_phase;
} JitteringFivePointEffect;

/* The projection callback reads the five points as GTE inputs and
 * takes only the low byte of each texture coordinate and extent. */
typedef struct FivePointProjectionBody {
    FadingProjectileSpellBody *owner;
    SVECTOR points[NOARISE_POINT_COUNT];
    u8 pad2C[8];
    SpriteColor color; /* Same tint at +0x34, read by project_linked_shape_quads. */
    u8 u0;
    u8 pad39;
    u8 v0;
    u8 pad3B;
    u8 u_span;
    u8 pad3D;
    u8 v_span;
    u8 pad3F;
    u16 tpage;
    u16 clut;
    u8 pad44[2];
    s16 width_divisor;
} FivePointProjectionBody;

/* The effect's own record; the 0x20-byte ObjectNodeHeader sits right before it. */
typedef struct EffectRecord {
    /* PAD: Bytes 0x04-0x47 keep the body layout. Nothing uses them after the node is cleared. */
    FadingProjectileSpellBody *owner;
    u8 pad_04[0x44];
    s16 timer;       /* 0x48: frames to wait in state 0 */
    s16 fade_step;   /* 0x4A: brightness removed per frame in state 1 */
    s16 state;       /* 0x4C: 0 = wait, 1 = fade the sprite */
} EffectRecord;

void update_motion_and_fade_sprite(EffectRecord *, ObjectPosition *, SpriteFrameState *);
s32 project_linked_shape_quads(struct FivePointProjectionBody *, struct ObjectPosition *unused_position,
                               struct SpriteFrameState *unused_sprite);
void animate_jittering_five_point_effect(JitteringFivePointEffect *effect);

#endif
