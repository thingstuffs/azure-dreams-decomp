#ifndef DUNGEON_OVL_18EE800_H
#define DUNGEON_OVL_18EE800_H
#include "dungeon/effect/spell_effect.h"
#include "sdk/libc.h"


#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/slus_callbacks.h"
#include "shared/object_node.h"
#include "shared/sprite_part_command.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
/* Body of the chasing star's trailing sparkle: the countdown its update ticks, and the sprite part command its sprite
 * source points at. */
typedef struct ChasingStarEffectBody {
    u8 pad_00[2];
    u16 remaining;
    u8 pad_04[0x1C];
    SpritePartTexture part;
} ChasingStarEffectBody;
typedef struct GrowingTimedSpriteBody {
    u8 pad_00[2];
    u16 remaining;
    u8 pad_04[0x48];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
} GrowingTimedSpriteBody;
typedef struct {
    u16 x;
    u16 y;
    u16 z;
} B32_818CFB74_ShortVec;
typedef struct {
    s16 x;
    u16 y;
} B32_818CFB74_OffsetPair;
typedef struct {
    B32_818CFB74_OffsetPair entry[8];
} B32_818CFB74_PackedOffsets;
typedef struct {
    u8 bytes[12];
} __attribute__((packed)) B32_818CFB74_PackedTemplate;
typedef struct {
    SpellEffectHeader spell;
    u8 padC[0x72];
    u16 variant7E;
    u8 pad80[4];
    s16 counter84;
    s16 advance86;
    s16 sentinel88;
    u8 pad8A[0x16];
    u8 valueA0;
    u8 valueA1;
    u8 padA2[6];
    ObjectNodeHeader *spawnA8;
    ObjectPosition *savedPositionAC;
} B32_818CFB74_State;
/* Body of the chasing star follow_entity_effect_and_cleanup spawns: its phase and a counter (the spawn
 * distance, then the updates counted in each phase), the steps left while it flies without a target, the
 * spell variant and direction it was spawned with, its sprite command template, the caster and its target,
 * the spell state it reports its end to, the target's and the caster's tiles, and its velocity. */
typedef struct ChasingStarMotionBody {
    s16 phase;
    s16 counter;
    s16 steps_left;
    u8 pad_06[0x2];
    s16 has_target;
    u8 pad_0A[0xB];
    u8 spell_variant;
    s16 direction;
    u8 pad_18[0x8];
    B32_818CFB74_PackedTemplate sprite_template;
    void *caster;
    void *target;
    B32_818CFB74_State *spell_state;
    s16 target_tile_x;
    s16 target_tile_y;
    s16 caster_tile_x;
    s16 caster_tile_y;
    u8 pad_40[0xC];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
} ChasingStarMotionBody;
typedef struct B32_818CF0E8_S_818CF0E8_7 {
    u8 pad_00[0x60];
    struct ActorRecord *target; /* actor handed to the target-record effect trigger */
} B32_818CF0E8_S_818CF0E8_7;
typedef struct SlidingGroundSpriteBody {
    u8 pad_00[0x2];
    u16 ticks_left;
    u16 frame_count;
    u8 pad_06[0x2];
    s16 hit_ground;
    u8 pad_0A[0x42];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_x;
    s32 accel_y;
    s32 accel_z;
} SlidingGroundSpriteBody;

/* Body for the jittered point and its linked shaded-point renderer. */
typedef struct JitteredTerrainSeekingPointBody {
    u8 pad_00[0x8];
    s32 color;
    u8 pad_0C[0x4];
    s32 unk_10;
    s16 unk_14;
    u8 pad_16[0x1C];
    s16 brightness;
    u8 pad_34[0xA0];
} JitteredTerrainSeekingPointBody;

s32 project_linked_shaded_points(JitteredTerrainSeekingPointBody *start_node, ObjectPosition *start_coords);
void advance_jittered_effect_toward_terrain(JitteredTerrainSeekingPointBody *object_data, ObjectPosition *source_data);
void create_jittered_terrain_seeking_point( void *source, s16 field_34, s32 field_28, s16 field_52, s16 offset_x, s16 offset_y, s16 offset_z);
void move_and_grow_timed_sprite(GrowingTimedSpriteBody *state, ObjectPosition *position, SpriteFrameState *object);
void tick_route_effect_countdown(ChasingStarEffectBody *record);
void advance_damped_ground_sliding_sprite(SlidingGroundSpriteBody *state, ObjectPosition *position, SpriteFrameState *sprite);
void update_chasing_star_effect(ChasingStarMotionBody *star_body, ObjectPosition *pos, SpriteFrameState *gfx);
void follow_entity_effect_and_cleanup(B32_818CFB74_State *state, ObjectPosition *position, SpriteFrameState *graphic);
ObjectNodeHeader *allocate_list_node(s32, ObjectNodeHeader **);
s32 register_node(void *, void *, ...);
s16 sample_terrain_surface_height(s32, s32, s16);
extern const B32_818CFB74_PackedOffsets sprite_route_direction_offsets;
extern s16 linked_point_effect_updated[5];
struct SpriteAttachmentEntry *get_sprite_attachment_vector(void *, void *, void *, s16);
void *func_8003DF74(void *, void *, void *, s32);
#include "dungeon/actor/state.h"
extern void drain_audio_commands_and_service_channels(void);
extern s32 generate_random_value(void);
#endif
