#ifndef DUNGEON_OVL_1936800_H
#define DUNGEON_OVL_1936800_H
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/sprite_part_command.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/effect/screen.h"
#include "sdk/libc.h"
#include "dungeon/globals.h"
#include "sdk/libgte.h"
#include "slus.h"

struct SpriteFrameState;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/dir_step.h"

/* Payload of the action object. The entity and motion data are separate objects. */
typedef struct TargetedDamageSpell {
    SpellEffectHeader spell;
    s16 reserved_0C;
    s16 direction;
    s16 ticks;
    s16 reserved_12;
    s16 active_child_count;
    s16 completed_a;
    s16 completed_b;
} TargetedDamageSpell;

/* Smooth shared state toward tracked target values and advance countdowns. */

/* Initializes a dispatch request and reports changes to its identifier and prior mode. */
/* Advance motion counters and position, and set completion flags past the lifetime. */
typedef s32 Row_81916AEC_unk32;


/* The flash reports each rendered frame to the spell that created it. */
typedef struct ScreenFlashBody {
    TargetedDamageSpell *owner;
} ScreenFlashBody;

/* The blue sprite follows its copied launch path until its lifetime expires. */
typedef struct DeceleratingSpriteEffect {
    TargetedDamageSpell *owner;
    s16 elapsed_ticks;
    s16 lifetime;
    s16 initial_speed;
    s16 heading;
} DeceleratingSpriteEffect;

/* Creates an object, initializes its visual state, and copies the initial data. */
typedef struct TargetCompletionEffectBody {
    TargetedDamageSpell *owner;
    u16 completion_count;
} TargetCompletionEffectBody;

/* Body of the trail sprite create_radial_effect_from_source places behind its source: the owner whose update
 * count it advances (copied from the source's first word) and the two angles of the direction it moves in. */
typedef struct OrbitTrailBody {
    TargetedDamageSpell *owner;
    u8 pad_04[0xA];
    s16 polar_angle;
    s16 heading;
} OrbitTrailBody;

/* Body of an orbiting projectile: create_orbit_projectile fills it and installs update_orbit_projectile. */
typedef struct OrbitProjectileBody {
    TargetedDamageSpell *owner;        /* body whose counters the projectile advances */
    u16 phase;
    u8 pad_06[0x8];
    s16 polar_angle;
    s16 azimuth;
    s16 negative_x;     /* set when the target lies below the start in x */
    ObjectNodeHeader *slots[3];     /* the three radial effects created for it */
} OrbitProjectileBody;

/* State shared by the orbiting sprite and the directed effect it creates on expiry. */
typedef struct AttachedRandomAngleEffectBody {
    /* PAD: Bytes 0x0E-0x1F, 0x2C-0xC7 keep the body layout. Nothing uses them after the node is cleared. */
    TargetedDamageSpell *owner;
    s16 phase;
    s16 timer;
    s16 launch_delay;
    u16 radius;
    s16 orbit_angle;
    u8 pad_0E[0x12];
    s32 target_x;
    s32 target_y;
    s32 target_z;
    u8 pad_2C[0x9C];
} AttachedRandomAngleEffectBody;

/* Advance the seven-stage action and its attached movement and effects. Every finished stage clears the tick
 * counter and steps to the next phase. */
void view_interpolation_update_address(void);
#include "engine/node/registration.h"
void SetTile(void *);
void AddPrim(void *, void *);
#include "engine/node/allocation.h"
#include "sdk/abs.h"
s32 resolve_record_orientation_or_fallback(void *, void *, void *, s32);
extern u8 camera_z_ease_pending_flag[16];

void D_800241E4(DeceleratingSpriteEffect *, ObjectPosition *, SpriteFrameState *);
#include "dungeon/effect/sprite/shared_entries.h"
void D_8002441C(ScreenFlashBody *, ObjectPosition *, SpriteFrameState *);
void D_8002457C(TargetCompletionEffectBody *, ObjectPosition *, struct SpriteFrameState *);
#include "dungeon/effect/sprite/rotating_entries.h"
extern SpritePartCommand orbit_projectile_trail_commands;
#include "dungeon/effect/sprite/rising_entries.h"
void D_80024C0C(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern SpritePartCommand orbit_projectile_sprite_source[];
#include "dungeon/effect/sprite/shared_entries.h"
void D_80025094(AttachedRandomAngleEffectBody *, ObjectPosition *, struct SpriteFrameState *);
#include "shared/entity_height_offsets.h"
struct TrackedCameraWork;
void interpolate_view_parameters(struct TrackedCameraWork *tracker);
s32 begin_view_parameter_transition(ObjectNodeHeader *unused, ObjectPosition *target_position, s32 request_value, s16 request_param);
void update_decelerating_sprite_effect(DeceleratingSpriteEffect *effect, ObjectPosition *transform, SpriteFrameState *sprite);
void *create_blue_decelerating_sprite(TargetedDamageSpell *owner, ObjectPosition *origin, ActorRecord *actor);
void queue_screen_flash_tile(ScreenFlashBody *flash, ObjectPosition *unused_position, SpriteFrameState *sprite);
void create_translucent_screen_quad(TargetedDamageSpell *owner);
void update_completion_counting_particle(TargetCompletionEffectBody *object_slot, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void *create_rotating_particle_sprite(OrbitProjectileBody *projectile, ObjectPosition *origin);
ObjectNodeHeader *create_radial_effect_from_source(OrbitProjectileBody *source, ObjectPosition *origin, s16 size_step);
void burst_orbit_projectile(OrbitProjectileBody *projectile, ObjectPosition *position, struct SpriteFrameState *visual);
void update_orbit_projectile(OrbitProjectileBody *motion, ObjectPosition *position, struct SpriteFrameState *sprite);
void *create_orbit_projectile(AttachedRandomAngleEffectBody *owner, ObjectPosition *start_pos);
void update_growing_orbit_sprite(AttachedRandomAngleEffectBody *effect, ObjectPosition *transform, struct SpriteFrameState *visual);
void * create_growing_orbit_sprite(void *object, ObjectPosition *src_transform, s16 effect_index);
void launch_effect_to_target_and_apply_damage(TargetedDamageSpell *action, ObjectPosition *motion, SpriteFrameState *visual);
#endif
