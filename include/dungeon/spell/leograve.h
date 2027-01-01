#ifndef DUNGEON_SPELL_LEOGRAVE_H
#define DUNGEON_SPELL_LEOGRAVE_H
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
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/dir_step.h"
#include "sdk/libgpu.h"

/* Payload of the action object. The entity and motion data are separate objects. */
typedef struct TargetedDamageSpell {
    SpellEffectHeader spell;
    s16 reserved_0C;
    s16 direction;
    s16 ticks;
    s16 reserved_12;
    s16 child_updates;
    s16 projectiles_completed;
    s16 burst_sprites_completed;
} TargetedDamageSpell;

/* The flash reports each rendered frame to the spell that created it. */
typedef struct ScreenFlashBody {
    TargetedDamageSpell *owner;
} ScreenFlashBody;

/* The blue sprite rises two units per tick from the spell's position. It slows along the caster's initial heading,
 * then steps back once before removal. */
typedef struct DeceleratingSpriteEffect {
    TargetedDamageSpell *owner;
    s16 elapsed_ticks;
    s16 lifetime;
    s16 initial_speed;
    s16 heading;
} DeceleratingSpriteEffect;

/* The particle reports each update and the end of its animation to the owning spell. */
typedef struct TargetCompletionEffectBody {
    TargetedDamageSpell *owner;
    u16 completion_count;
} TargetCompletionEffectBody;

/* Body of the trail sprite create_orbit_projectile_trail places behind its source: the owner whose update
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
    ObjectNodeHeader *trail_nodes[3];     /* the three radial effects created for it */
} OrbitProjectileBody;

/* The sprite moves outward at a fixed angle as it grows. When its delay ends, it passes the spell and target
 * coordinates to a new projectile and removes itself. */
typedef struct AttachedRandomAngleEffectBody {
    /* PAD: Bytes 0x0E-0x1F, 0x2C-0xC7 keep the body layout. Nothing uses them after the node is cleared. */
    TargetedDamageSpell *owner;
    s16 phase;
    s16 timer;
    s16 launch_delay;
    s16 radius;
    s16 orbit_angle;
    u8 pad_0E[0x12];
    s32 target_x;
    s32 target_y;
    s32 target_z;
    u8 pad_2C[0x9C];
} AttachedRandomAngleEffectBody;

/* Advance the seven-stage action and its attached movement and effects. The first six stages clear the tick counter
 * when they finish and step to the next; the last waits for the child effects to end and removes the spell. */
#include "engine/node/registration.h"
#include "engine/node/allocation.h"
#include "sdk/abs.h"
#include "engine/scene.h"
extern u8 camera_z_ease_pending_flag[16];

#include "dungeon/effect/sprite/shared_entries.h"
#include "dungeon/effect/sprite/rotating_entries.h"
extern SpritePartCommand orbit_projectile_trail_commands;
#include "dungeon/effect/sprite/rising_entries.h"
extern SpritePartCommand orbit_projectile_sprite_source[];
#include "dungeon/effect/sprite/shared_entries.h"
#include "shared/entity_height_offsets.h"
struct ViewSlotWork;
void interpolate_view_parameters(struct ViewSlotWork *tracker);
s32 begin_view_parameter_transition(ObjectNodeHeader *unused, ObjectPosition *target_position,
                                    s32 transition_frames_left, s16 view_offset_z);
void update_decelerating_sprite_effect(DeceleratingSpriteEffect *effect, ObjectPosition *position,
                                       SpriteFrameState *sprite);
void *create_blue_decelerating_sprite(TargetedDamageSpell *owner, ObjectPosition *origin, ActorRecord *actor);
void queue_screen_flash_tile(ScreenFlashBody *flash, ObjectPosition *unused_position, SpriteFrameState *sprite);
void create_translucent_screen_quad(TargetedDamageSpell *owner);
void update_completion_counting_particle(TargetCompletionEffectBody *body, ObjectPosition *unused_position,
                                         struct SpriteFrameState *sprite);
void *create_rotating_particle_sprite(OrbitProjectileBody *projectile, ObjectPosition *origin);
ObjectNodeHeader *create_orbit_projectile_trail(OrbitProjectileBody *source, ObjectPosition *origin, s16 size_step);
void burst_orbit_projectile(OrbitProjectileBody *projectile, ObjectPosition *position, struct SpriteFrameState *sprite);
void update_orbit_projectile(OrbitProjectileBody *motion, ObjectPosition *position, struct SpriteFrameState *sprite);
void *create_orbit_projectile(AttachedRandomAngleEffectBody *source, ObjectPosition *start_pos);
void update_growing_radial_sprite(AttachedRandomAngleEffectBody *effect, ObjectPosition *position,
                                  struct SpriteFrameState *sprite);
void *create_growing_radial_sprite(TargetedDamageSpell *owner, ObjectPosition *src_transform, s16 effect_index);
void update_leograve_spell(TargetedDamageSpell *action, ObjectPosition *position, SpriteFrameState *sprite);
#endif
