#ifndef DUNGEON_SPELL_DEWALL_H
#define DUNGEON_SPELL_DEWALL_H
struct SpriteFrameState;

struct ObjectPosition;
#include "common.h"
#include "dungeon/effect/particle/rotating_effect_quad.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "dungeon/effect/particle.h"
/* Payload created with the 0x211 colored point node and read by its draw callback. */
typedef struct TerrainSeekingPointBody {
    /* PAD: Bytes 0x00-0x07, 0x0C-0x13, 0x16-0x31, 0x36-0x47 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x8];
    s32 color;
    u8 pad_0C[0x8];
    s16 direction;
    u8 pad_16[0x1C];
    s16 intensity;
    s16 divisor;
    u8 pad_36[0x12];
    s32 z_velocity;
} TerrainSeekingPointBody;

enum DewallFlickerPhase {
    DEWALL_BASE_U = 0,
    DEWALL_SHIFTED_U = 1,
};

/* Target travel, particle emission, and timed color state for the spell callback. */
typedef struct TargetParticleStatusSpellBody {
    SpellEffectHeader spell;
    u8 pad_0C[0x68];
    s16 dest_x;
    s16 dest_y;
    s16 dest_z;
    u8 render_flags;
    u8 pad_7B[0x1];
    s16 travel_ticks;
    u8 pad_7E[0x2];
    s16 direction;
    u8 pad_82[0x2];
    s16 phase_timer;
    u8 pad_86[0x2];
    s16 burst_started;
    u8 pad_8A[0x12];
    s16 orbit_quad_tag;
    u8 pad_9E[0x2];
    s16 flicker_phase;
    SpritePartTexture sprite_part;
    u8 front_tile_x;
    u8 front_tile_y;
} TargetParticleStatusSpellBody;
/* The radius starts in 16.16. Keep eight fraction bits for the trig product. */
enum {
    SPHERE_TURN_SHIFT = 12,
    SPHERE_TRIG_SHIFT = 12,
    SPHERE_RADIUS_SHIFT = 8,
    SPHERE_PRODUCT_SHIFT = 8 + SPHERE_TRIG_SHIFT,
    SPHERE_DEPTH_OFFSET = 6,
    SPHERE_UV_CARRY = 0x100
};

/* The status spell registers the sphere renderer and spark update on this child. */
typedef struct TexturedSparkSphereBody {
    s16 mode;
    s16 timer;
    u8 pad04[6];
    s16 columns;
    s16 rows;
    s16 latitude_span;
    s16 longitude_offset;
    s16 unk_12;
    u8 pad14[6];
    s16 current_radius;
    s16 unk_1C;
    u8 pad1E[0xE];
    SpritePartTexture sprite_source;
    ActorRecord *owner;
    ActorRecord *target;
    TargetParticleStatusSpellBody *spell;
    u8 pad44[0x24];
    Fixed1616 radius;
    u8 pad6C[8];
    s32 velocity;
    u8 pad78[8];
    s32 acceleration;
} TexturedSparkSphereBody;
s32 project_linked_quad_record(RotatingEffectQuadBody *, ObjectPosition *, SpriteFrameState *);
s32 draw_chained_sphere_meshes(TexturedSparkSphereBody *, ObjectPosition *, SpriteFrameState *);
s32 project_colored_point(TerrainSeekingPointBody *, struct ObjectPosition *, struct SpriteFrameState *unused_sprite);
void update_point_effect_toward_terrain(TerrainSeekingPointBody *, ObjectPosition *);
void update_effect_quad_and_completion(RotatingEffectQuadBody *, ObjectPosition *, SpriteFrameState *);
void update_dewall_sphere_effect(TexturedSparkSphereBody *, ObjectPosition *, SpriteFrameState *);
void apply_water_protect_status(ActorRecord *entity, s32 variant, ActorRecord *caster);
/* Set to 1 by the updates of the particles; the spell removes itself when it finds 0 here and clears it otherwise. */
extern s16 sphere_particle_effect_updated;
/* Each native module importing these text bytes declares them in a header of its own module contract. */
extern u8 water_protect_text[38];
extern SpritePartTexture animated_effect_burst_sprite_source;
extern SpritePartTexture animated_effect_sprite_source;
extern SpritePartTexture animated_effect_target_sprite_source;
extern SpritePartTexture spark_burst_sprite_source;

#endif
