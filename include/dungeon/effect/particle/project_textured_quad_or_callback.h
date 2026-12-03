#ifndef DUNGEON_OVL_1894800_H
#define DUNGEON_OVL_1894800_H

struct ObjectPosition;
#include "common.h"
#include "dungeon/effect/particle/rotating_effect_quad.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/spell_effect.h"
#include "modules/dungeon_native_abi.h"
typedef struct LinkedRenderNode {
    u8 pad0[8];
    void *context;
    void *data;
} LinkedRenderNode;

/* Payload created with the 0x211 colored point node and read by its draw callback. */
typedef struct TerrainSeekingPointBody {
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
    s16 burst_done;
    u8 pad_8A[0x12];
    u16 quad_marker;
    u8 pad_9E[0x2];
    s16 flicker_phase;
    SpritePartTexture sprite_part;
    u8 front_tile_x;
    u8 front_tile_y;
} TargetParticleStatusSpellBody;
/* The status spell registers the sphere renderer and spark update on this child. */
typedef struct SphereSpriteSource {
    SpritePartCommand command;
} __attribute__((packed)) SphereSpriteSource;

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
    SphereSpriteSource sprite_source;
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
void project_textured_quad_or_callback(void *,struct ObjectPosition *, SpriteFrameState *, s16);
void draw_textured_sphere_mesh(TexturedSparkSphereBody *, ObjectPosition *, SpriteFrameState *, u16);
s32 project_linked_quad_record(void *, ObjectPosition *, SpriteFrameState *);
s32 draw_chained_object_records(TexturedSparkSphereBody *, ObjectPosition *, SpriteFrameState *);
s32 project_colored_point(TerrainSeekingPointBody *, ObjectPosition *);
void advance_point_effect_toward_terrain(TerrainSeekingPointBody *, ObjectPosition *);
void update_effect_quad_and_completion(RotatingEffectQuadBody *, ObjectPosition *, SpriteFrameState *);
void spawn_randomized_spark_burst(TexturedSparkSphereBody *, ObjectPosition *, SpriteFrameState *);
void apply_water_protect_status(ActorRecord *entity, s32 direction, void *unused);
/* Signed two-byte view of the first counter; indexed reads use its address. */
extern s16 sphere_particle_effect_updated;
extern const u8 no_effect_target_prefix[48];
extern const u8 no_effect_target_period[4];
extern u8 water_protect_text[38];
extern SphereSpriteSource animated_effect_burst_sprite_source;
extern SpritePartTexture animated_effect_sprite_source;
extern SphereSpriteSource animated_effect_target_sprite_source;
extern SphereSpriteSource spark_burst_sprite_source;

#endif
