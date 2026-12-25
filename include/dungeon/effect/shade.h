#ifndef DUNGEON_EFFECT_SHADE_H
#define DUNGEON_EFFECT_SHADE_H
struct DampedFadeBody;
#include "shared/dungeon_effect_source.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
void apply_random_value_gain(ActorRecord *target, int amount_param, ActorRecord *source);
void apply_conditional_target_effect(ActorRecord *target, s32 packedValue, ActorRecord *source);
struct ColorEffectSource;
struct TimedParticleEmitter;
void create_owner_color_sprite(struct ColorEffectSource *source, unsigned int color);


struct FadingMotionParticleBody;
void advance_damped_effect_motion(struct FadingMotionParticleBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);

void *create_fading_particle_ring(void *owner_body, ObjectPosition *origin, s32 unused, s32 object_value);

/* Callback entry points. */
struct RotatingFadeQuadBody;
struct RadialEffectSegmentBody;
int build_sorted_effect_quads(struct RotatingFadeQuadBody *quad_entry);
void advance_damped_effect_and_expire(struct DampedFadeBody *effect, ObjectPosition *motion);

/* Functions and data declared for other files. */
short check_forward_collision_and_height(ObjectPosition *position, ActorRecord *actor);

#include "shared/object_node.h"

/* Direction and owner link for the U-Boat's tracked sprite. */
typedef struct OwnerFacingEffectBody {
    /* PAD: Bytes 0x00-0x29, 0x2C-0x93, 0x98-0xAB keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x2A];
    s16 facing;
    u8 pad_2C[0x68];
    s16 view_sector; /* starts at the owner angle, then tracks the camera sector */
    s16 action_timer; /* the slot of ActorRecord.action_timer, set to 120; never read */
    u8 pad_98[0x14];
    ObjectNodeHeader *owner;
} OwnerFacingEffectBody;

void update_owner_sprite_facing(OwnerFacingEffectBody *effect, ObjectPosition *position_data, SpriteFrameState *sprite);

void spawn_randomized_directional_effect(ObjectNodeHeader *parent, short angle, int effect_value, int unused_particle_value);

#include "shared/sprite_part_command.h"

/* Body of the spinning glow create_attached_effect puts on a guarded actor: update_attached_effect follows the
 * actor's position and removes the glow when the actor's damage guard ends. */
typedef struct AttachedEffectBody {
    /* PAD: Bytes 0x00-0x59, 0x5E-0x75, 0x82-0x87 keep the body layout.
     * Nothing uses them after the node is cleared. Observed in a running object. */
    u8 pad_00[0x5A];
    u16 color_mask; /* update_attached_effect raises the red, green and blue channel on bits 1, 2 and 4; the one creator stores 0x78 */
    s16 unk_5C;
    u8 pad_5E[0x18];
    SpritePartTexture part; /* the sprite's one part command (the sprite source points here) */
    u8 pad_82[0x6];
    void *target; /* the guarded actor's body */
} AttachedEffectBody;

struct ResolvedItemProjectile;
void create_attached_effect(struct ResolvedItemProjectile *owner, ObjectPosition *unused_motion, SpriteFrameState *unused_sprite);

void create_colored_effect_with_sound(ObjectNodeHeader *anchor, s32 color, unsigned short sound_id);

#include "sdk/libgte_matrix.h"

/* Body of the 0x212 particle a TimedParticleEmitter spawns. The initializer (init_fading_particle_from_emitter
 * here, initialize_source_position_object in the head bank) saves the emitter and copies its color; the damped,
 * jittering and centered updates fade that color by remaining_ticks / initial_ticks. The head-bank sector
 * particles also orbit an origin (angle, radius) and carry their own sprite command; the SLUS emitters leave
 * those members unused. */
typedef struct FadingMotionParticleBody {
    u8 pad_00[0xC];
    SpriteColor color;
    u8 pad_10[0xE];
    s16 remaining_ticks;
    s16 initial_ticks;
    u8 pad_22[0x2];
    struct TimedParticleEmitter *source_emitter;
    s16 angle;
    s16 radius;
    u8 pad_2C[0xC];
    u16 origin_x;
    u16 origin_y;
    u8 pad_3C[4];
    u16 origin_z;
    SpritePartTexture command;
} FadingMotionParticleBody;

void init_fading_particle_from_emitter(ObjectNodeHeader *object, struct TimedParticleEmitter *emitter, ObjectPosition *position, s32 unused_spawn_context);
void emit_randomized_relative_particles(struct TimedParticleEmitter *emitter, ObjectPosition *position, s32 spawn_context);
void emit_particles_until_expired(struct TimedParticleEmitter *emitter, ObjectPosition *position, s32 init_param);
void create_colored_effect_with_event(ObjectNodeHeader *anchor, s32 color, unsigned short event_id);

s32 draw_linked_depth_sliced_quads(struct RadialEffectSegmentBody *payload, struct ObjectPosition *position, struct SpriteFrameState *render_state);

void *create_effect_object_groups(s16 x, s16 y, s16 z);
s32 draw_adjacent_row_quads(void);
void project_depth_sliced_quads(struct RadialEffectSegmentBody *geometry, ObjectPosition *position, SpriteFrameState *render_state, s16 depth_bias);

void begin_u_boat_submerge(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor);

/* The source object a colored effect follows. */
typedef struct ColorEffectSource {
    u8 pad_00[8];
    ObjectPosition *position;
} ColorEffectSource;

/* The colored effect object; update_callback takes the object node header's callback slot type. */
typedef struct SourceColorEffect {
    u8 pad_00[8];
    ObjectPosition *position;
    SpriteFrameState *render;
    void (*update_callback)();
    u8 pad_14[0x18];
    u32 color;
    u8 pad_30[0xE];
    s16 lifetime;
    u8 pad_40[4];
    ColorEffectSource *source;
} SourceColorEffect;
void create_parent_particle_color_effect(struct ColorEffectSource *source, u32 color);
void create_periodic_source_color_effect(struct ColorEffectSource *source, u32 color);
void create_alternating_tick_color_effect(struct ColorEffectSource *source, u32 color);

extern u8 conditional_status_message[9];

/* The directed spell retains child progress and the travel duration. */
typedef struct DirectedMovementSpell {
    SpellEffectHeader spell;
    s16 active_child_count;
    u8 pad_0E[2];
    s16 direction;
    s16 timer;
    s16 duration;
} DirectedMovementSpell;

/* The directed spell creates this quad with a copy of its motion.
 * Its update cycles the CLUT and fades the bottom two vertices. */
typedef struct MotionCopyQuadBody {
    DirectedMovementSpell *owner;
    s16 timer;
    s16 unk_06;
    u16 clut;
    u8 intensity;
} MotionCopyQuadBody;

void *create_motion_copy_sprite(DirectedMovementSpell *owner, ObjectPosition *origin);

/* A dimmed copy of the burst spins and fades for sixteen ticks. */
typedef struct DimmedCopyBody {
    DirectedMovementSpell *owner;
    s16 elapsed_ticks;
    s16 unk_06;
} DimmedCopyBody;

/* The color-cycling child moves and grows before emitting its burst. */
typedef struct ColorCyclingBurstEffect {
    DirectedMovementSpell *owner;
    u8 pad_04[0xA];
    u16 phase;
    s16 elapsed_ticks;
    s16 color_step;
    s16 duration;
} ColorCyclingBurstEffect;

/* The color burst passes its owner to each rising sprite. */
typedef struct VerticalDriftBody {
    DirectedMovementSpell *owner;
    u16 age;
    s16 unk_06;
} VerticalDriftBody;

void *create_random_rotation_effect(ColorCyclingBurstEffect *source, ObjectPosition *origin, s16 direction);
void update_vertical_drift_effect(VerticalDriftBody *body, ObjectPosition *motion, SpriteFrameState *sprite);

struct ObjectNodeHeader *create_random_variant_effect(DirectedMovementSpell *owner, ObjectPosition *origin);
struct ObjectNodeHeader *create_scaled_rotation_effect(DirectedMovementSpell *owner, ObjectPosition *origin);

struct GradientLineParticleBody;
void emit_particle_then_wait_for_path_release(struct GradientLineParticleBody *effect, ObjectPosition *transform, SpriteFrameState *visual);


/* Node callbacks with no C caller: the runtime shows each installed by its creator and called by the node
 * update or draw dispatcher. Declared here so the definitions are checked against one prototype. */
s32 draw_shaded_textured_quad(MotionCopyQuadBody *sprite, ObjectPosition *position);
void animate_color_cycling_sprite_burst(ColorCyclingBurstEffect *effect, ObjectPosition *motion_arg, SpriteFrameState *visual);
void update_fading_drift_effect(DimmedCopyBody *body, ObjectPosition *position, SpriteFrameState *visual);
void update_fading_intensity_effect(MotionCopyQuadBody *obj);

#endif
