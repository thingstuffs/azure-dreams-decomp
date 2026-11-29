#ifndef DUNGEON_MONSTER_KEWNE_H
#define DUNGEON_MONSTER_KEWNE_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"



void advance_actor_path_and_facing(ActorRecord *body, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *actor);

void update_sleeping_kewne(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *render_record, ActorRecord *actor_state);
void advance_kewne_trail_attack(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_kewne_ellipse_attack(ActorRecord *body, ObjectPosition *movement, SpriteFrameState *sprite, ActorRecord *actor);

void advance_kewne_leap_attack(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void update_actor_animation_and_behavior(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);

/* Directional frame entries; the full allocation extent is not inferred. */
extern u8 kewne_direction_frames[];

void create_linked_child_object(ActorRecord *parent_state);
void create_linked_source_object(ActorRecord *source_actor);
/* The ellipse follows the source node and fades when its action phase changes. */
typedef struct KewneEllipseEffect {
    s32 outer_color;
    s32 inner_color;
    u8 pad_08[4];
    s16 *source_facing;
    u8 *source_phase;
    u8 pad_14[2];
    u8 phase_at_spawn;
    u8 state;
    u8 pad_18[4];
    ObjectPosition *source_position;
} KewneEllipseEffect;

/* The ellipse spawns these sprites with a direction and a decaying speed. */
typedef struct KewneMotionSprite {
    u8 pad_00[0x14];
    s16 direction;
    u8 pad_16[0x1C];
    s16 speed;
} KewneMotionSprite;

void advance_directional_effect_motion(KewneMotionSprite *state, ObjectPosition *position);
void spawn_randomized_motion_sprite(struct ObjectNodeHeader *parent, s16 direction, s32 value);
void update_ellipse_ring_effect(KewneEllipseEffect *effect, ObjectPosition *position, SpriteFrameState *sprite);

void create_ellipse_ring_effect(struct ObjectNodeHeader *parent, s16 *source_facing, u8 *source_phase);
void update_kewne_actor(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

void *spawn_kewne_actor(s16 spawn_flags, s16 grid_x, s16 grid_y, s16 height);

void update_kewne_recoil(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void advance_turn_animation_and_restore_heading(ActorRecord *actor, ObjectPosition *unused, SpriteFrameState *animation, ActorRecord *transform_in);

void start_kewne_attack_action(ActorRecord *controller, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *actor);

#include "shared/dungeon_moving_views.h"
/* Each linked trail sprite follows its source after a different number of samples. */
typedef struct SpriteTrailHistory {
    u8 pad_00[0xC];
    s16 *source_facing;
    u8 pad_10[7];
    u8 fade_in_done;
    SpriteFrameState *source_sprite;
    ObjectPosition *source_position;
    u16 x_history[3];
    u16 y_history[3];
    u16 z_history[3];
    u8 pad_32[2];
    s16 delay;
} SpriteTrailHistory;

void create_three_trail_objects(struct ObjectNodeHeader *source, s16 *source_facing);
void update_effect_fade_and_history(SpriteTrailHistory *effect, ObjectPosition *position, SpriteFrameState *primitive);

void update_kewne_charge_counter(ActorRecord *actor_state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
