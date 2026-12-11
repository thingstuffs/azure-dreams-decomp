#ifndef DUNGEON_OVL_18B2800_H
#define DUNGEON_OVL_18B2800_H
#include "common.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/tile_object.h"
#include "modules/dungeon_native_abi.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"

/* Body of the launched projectile spell (the module entry update_launched_projectile_effect): the spell header,
 * its direction, the updates counted in a phase and the phase's length, the child sprites alive (each child's
 * update raises it every tick), the target point and a status byte. */
typedef struct LaunchedProjectileSpellBody {
    SpellEffectHeader spell;
    u16 unk_0C;
    s16 direction;
    s16 timer;
    s16 duration;
    u16 active_children;
    s16 x;
    s16 y;
    s16 z;
    u8 status;
} LaunchedProjectileSpellBody;

/* Target coordinates passed to terrain helpers; the original work area is
 * sixteen bytes, followed by the independent orientation probe and flags. */
typedef struct EffectTargetPosition {
    Fixed1616 x, y, z;
    u8 pad_0C[4];
} EffectTargetPosition;
typedef struct B22_81893474_Scratch {
    EffectTargetPosition work;
    u8 gap[8];
    s16 probe[3];
    u8 result_gap[2];
    s16 result;
    u16 map_flags;
} B22_81893474_Scratch;
typedef struct AnimatedSpriteBurstBody {
    LaunchedProjectileSpellBody *counter_state;
    u16 update_count;
    s16 update_limit;
} AnimatedSpriteBurstBody;
typedef struct VerticalAccelerationSpriteBody {
    LaunchedProjectileSpellBody *target;
    s16 update_count;
    s16 update_limit;
} VerticalAccelerationSpriteBody;
typedef struct TimedTransformCopyEffectBody {
    LaunchedProjectileSpellBody *linked_counter;
    s16 frame;
    s16 frame_limit;
} TimedTransformCopyEffectBody;
typedef struct B22_81892C5C_S_81892C5C_4 {
    u8 pad_00[0x3]; u8 unk_03;
    u8 unk_04;
    u8 unk_05;
    u8 unk_06;
    u8 unk_07;
    u16 unk_08;
    u16 unk_0A;
    u16 unk_0C;
    u16 unk_0E;
    u16 unk_10;
    u16 unk_12;
    u32 unk_14;
} B22_81892C5C_S_81892C5C_4;
/* Body of the spinning sprite create_randomly_rotated_sprite_object makes: the spell whose update count it
 * advances, and the updates counted against the limit at which it is removed. */
typedef struct AcceleratingSpinSpriteBody {
    u8 pad_00[0xC];
    LaunchedProjectileSpellBody *spell;
    s16 timer;
    s16 limit;
} AcceleratingSpinSpriteBody;
void advance_accelerating_spin_effect(AcceleratingSpinSpriteBody *spin, ObjectPosition *motion, SpriteFrameState *aux);
void *create_randomly_rotated_sprite_object(LaunchedProjectileSpellBody *context, ObjectPosition *src_data, s16 state_value);
void accelerate_and_expire_animated_sprite(VerticalAccelerationSpriteBody *step_state, ObjectPosition *accumulator, SpriteFrameState *target);
void *create_vertical_acceleration_sprite(LaunchedProjectileSpellBody *owner, ObjectPosition *source_transform, s16 variant);
void expire_counted_child_effect(TimedTransformCopyEffectBody *counter_state);
s32 draw_red_triangle_fan(TimedTransformCopyEffectBody *effect, ObjectPosition *center);
void *create_timed_transform_copy_effect(LaunchedProjectileSpellBody *object_arg, ObjectPosition *source_data, s16 initial_value, s16 field_delta);
void emit_animated_transform_copies(AnimatedSpriteBurstBody *state, ObjectPosition *draw_context, SpriteFrameState *update_context);
void step_sprite_height_and_animation(AnimatedSpriteBurstBody *entry, ObjectPosition *source, SpriteFrameState *target);
void create_animated_sprite_burst(LaunchedProjectileSpellBody *source, ObjectPosition *initial_data, s16 status_param);
void update_launched_projectile_effect(LaunchedProjectileSpellBody *effect_state, ObjectPosition *effect_motion, SpriteFrameState *color_part);
extern s32 func_80065530(void *, void *, void *, void *, void *, void *, void *, void *);
extern s32 generate_random_value(void);
extern void func_80042640(void *, s32);
extern void *create_actor_at_tile(u8, s16, s16, s16); /* Unprototyped: this call retains its local argument widths */
extern void initialize_timed_motion_step(u16, u32);
extern s16 get_surface_height_at_record(void *);
extern s32 resolve_record_orientation_or_fallback(void *, void *, void *, s32);
extern s32 animated_sprite_burst_frames;
#endif
