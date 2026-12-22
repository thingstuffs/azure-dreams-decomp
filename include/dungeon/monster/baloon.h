#ifndef DUNGEON_MONSTER_BALOON_H
#define DUNGEON_MONSTER_BALOON_H

#include "common.h"
#include "dungeon/data.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/motion.h"

struct ObjectNodeHeader;
void spawn_directional_random_velocity_effect(struct ObjectNodeHeader *source, s32 angle);


void advance_actor_hop_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);



void advance_actor_animation_and_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_actor_approach_descent_return(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_monster_staged_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_ptr);

void update_baloon_turn_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* Directional template constructor used by the Baloon rise effect. */
void create_baloon_translucent_copy(void *unused, ObjectPosition *source_motion,
    SpriteFrameState *source_sprite, ActorRecord *actor);

void spawn_angled_random_velocity_effect(ObjectNodeHeader *parent, u32 angle, s32 effect_param);

/* Timer and fade divisor for a directional random-velocity effect. */
typedef struct DirectionalRandomVelocityEffectBody {
    u8 pad_00[0xA];
    u16 angle;
    s16 lifetime;
    s16 lifetime_divisor;
} DirectionalRandomVelocityEffectBody;

/* Motion, terrain-collision state, and lifetime for an origin-relative effect. */
typedef struct OriginMotionEffectBody {
    u8 pad_00[0x2];
    s16 state;
    u8 pad_04[0x8];
    s16 lifetime;
    s16 lifetime_divisor;
    u8 pad_10[0x8];
    u16 animation_counter;
    u8 pad_1A[0x12];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
} OriginMotionEffectBody;



void update_effect_collision_and_lifetime(OriginMotionEffectBody *effect,
    ObjectPosition *position, SpriteFrameState *visual);

void start_baloon_facing_pose(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

void teleport_baloon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void advance_baloon_along_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_for_baloon_activity(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor);
s32 try_baloon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_baloon_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *unused_sprite, ActorRecord *actor);

struct SpriteDecayState;
void D_800D707C(struct SpriteDecayState *state, ObjectPosition *motion, SpriteFrameState *sprite);

extern ActorDirectionStep baloon_motion_direction_vectors[8];
extern u8 baloon_hurt_direction_frames[];
extern u8 baloon_hop_start_direction_frames[];
extern u8 baloon_landing_direction_frames[];
extern u8 baloon_attack_strike_direction_frames[8];
extern u8 baloon_spell_direction_frames[8];
extern u8 baloon_reset_direction_frames[];
extern u8 baloon_teleport_start_direction_frames[];
extern u8 baloon_teleport_burst_direction_frames[];
extern u8 baloon_translucent_effect_direction_frames[];

extern u8 dungeon_baloon_ascent_current_level_tail_message[];
extern u8 dungeon_baloon_ascent_impossible_message[];
extern u8 dungeon_baloon_ascent_top_floor_message[];
extern u8 dungeon_baloon_ascent_with_infix_message[];
struct AnchoredDirectionalObjectBody;
void D_800D6FEC(struct AnchoredDirectionalObjectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void advance_damped_fading_effect(DirectionalRandomVelocityEffectBody *, ObjectPosition *, SpriteFrameState *);
void update_baloon_motion_and_facing(ActorRecord *, ObjectPosition *, SpriteFrameState *);

extern ActorActionHandler baloon_callbacks[];

/* Functions and data declared for other files. */
void create_anchored_directional_object(ActorRecord *unused_actor, ObjectPosition *source_motion, SpriteFrameState *source_sprite, ActorRecord *facing_source, s32 initial_value);

void begin_baloon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
void create_timed_collision_effect(struct ActorRecord *unused_actor, struct ObjectPosition *origin_ptr_in, struct SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y, s16 offset_z);

/* update_baloon_turn_action at 0x80171F1C. */
void baloon_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Linked copy of random_below_limit. */
s32 func_80167088(s32);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum BaloonState {
    BALOON_STATE_TELEPORT = 0x17, /* teleport to another tile */
    BALOON_STATE_CARRY_UP = 0x18, /* carry the player to the next floor */
};

#endif
