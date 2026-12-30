#ifndef DUNGEON_SPELL_DEAROCK_H
#define DUNGEON_SPELL_DEAROCK_H
struct ObjectPosition;
struct SpriteFrameState;
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/launched_effect_scratch.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/tile_object.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "dungeon/system/random.h"
#include "engine/scene.h"
#include "dungeon/actor/position.h"

/* Body of the launched projectile spell (the module entry update_dearock_spell): the spell header, its
 * direction, the updates counted in a phase and the phase's length, the child sprite updates since the last pass of the
 * spell (each child's update adds one; 0: no child is left), the target point and a status byte. */
typedef struct LaunchedProjectileSpellBody {
    SpellEffectHeader spell;
    u16 unused_0C;
    s16 direction;
    s16 timer;
    s16 duration;
    s16 child_updates;
    s16 x;
    s16 y;
    s16 z;
    u8 spawn_kind;
} LaunchedProjectileSpellBody;

typedef struct AnimatedSpriteBurstBody {
    LaunchedProjectileSpellBody *counter_state;
    s16 update_count;
    s16 update_limit;
} AnimatedSpriteBurstBody;
typedef struct VerticalAccelerationSpriteBody {
    LaunchedProjectileSpellBody *owner;
    s16 update_count;
    s16 update_limit;
} VerticalAccelerationSpriteBody;
typedef struct TimedTransformCopyEffectBody {
    LaunchedProjectileSpellBody *linked_counter;
    s16 frame;
    s16 frame_limit;
} TimedTransformCopyEffectBody;
/* Flat polyline, three screen points and the GPU end marker. */
typedef struct ThreePointLinePacket {
    GpuLinkTag tag;
    u8 r, g, b, code;
    u16 x0, y0;
    u16 x1, y1;
    u16 x2, y2;
    u32 terminator;
} ThreePointLinePacket;
/* Body of the spinning sprite create_randomly_rotated_sprite_object makes: the spell whose update count it
 * advances, and the updates counted against the limit past which it is removed. */
typedef struct AcceleratingSpinSpriteBody {
    u8 pad_00[0xC];
    LaunchedProjectileSpellBody *spell;
    s16 timer;
    s16 limit;
} AcceleratingSpinSpriteBody;
void spin_sprite_and_accelerate_upward(AcceleratingSpinSpriteBody *spin, ObjectPosition *position,
                                       SpriteFrameState *sprite);
void *create_randomly_rotated_sprite_object(LaunchedProjectileSpellBody *spell, ObjectPosition *origin, s16 tick_limit);
void accelerate_and_expire_animated_sprite(VerticalAccelerationSpriteBody *step_state, ObjectPosition *position,
                                           SpriteFrameState *sprite);
void *create_vertical_acceleration_sprite(LaunchedProjectileSpellBody *owner, ObjectPosition *source_transform,
                                          s16 update_limit);
void expire_counted_child_effect(TimedTransformCopyEffectBody *counter_state);
s32 draw_expanding_red_ring(TimedTransformCopyEffectBody *effect, struct ObjectPosition *position,
                            struct SpriteFrameState *unused_sprite);
void *create_timed_red_ring(LaunchedProjectileSpellBody *owner, ObjectPosition *origin, s16 frame_limit, s16 z_offset);
void animate_sprite_and_emit_red_rings(AnimatedSpriteBurstBody *body, ObjectPosition *position,
                                       SpriteFrameState *sprite);
void step_sprite_height_and_animation(AnimatedSpriteBurstBody *body, ObjectPosition *position,
                                      SpriteFrameState *sprite);
void create_animated_sprite_burst(LaunchedProjectileSpellBody *source, ObjectPosition *origin, s16 update_limit);
void update_dearock_spell(LaunchedProjectileSpellBody *effect_state, ObjectPosition *position,
                          SpriteFrameState *sprite);
extern s32 animated_sprite_burst_frames;
#endif
