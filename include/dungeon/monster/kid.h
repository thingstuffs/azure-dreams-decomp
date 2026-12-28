#ifndef DUNGEON_MONSTER_KID_H
#define DUNGEON_MONSTER_KID_H

#include "shared/dungeon_effect_status.h"

#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Body of the trail particle of Kid's staged movement: update_kid_leap_attack allocates the node, fills
 * translation and rotation and installs update_effect_trajectory_and_sprite. That moves a vertex along a parabola (its
 * Z grows by 10 an update, X follows from the square of Z), transforms it into the particle's position and removes the
 * node when the sprite has faded (phase 1). */
typedef struct KidTrailParticleBody {
    u8 pad_00[0x4];
    u16 vertex_x; /* first element of the vertex transformed each frame */
    u8 pad_06[0x2];
    u16 vertex_z;
    u8 pad_0A[0x2];
    SVECTOR translation;
    SVECTOR rotation;
    u8 pad_1C[0x2C];
    s16 trail_parameter;
    u8 pad_4A[0x2];
    s16 phase;
} KidTrailParticleBody;



void advance_stored_actor_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

void wait_for_hovering_monster_mp_and_restart_bob(ActorRecord *action, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);
void update_sleeping_kid(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);



/* The spawner stands once in each load slot. */
struct ActorRecord *spawn_kid(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void advance_kid_defeat_sequence(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void update_kid_leap_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *tile, ActorRecord *actor);

/* Callback entry points. */
typedef struct RandomlyRotatedOffsetEffectBody {
    u8 red;
    u8 green;
    u8 blue;
    u8 pad_03[0x17];
    s16 lifetime;
    u8 pad_1C[0xC];
    u8 sprite_source[12];
} RandomlyRotatedOffsetEffectBody;
void animate_effect_colors(RandomlyRotatedOffsetEffectBody *effect_state, ObjectPosition *unused_position, SpriteFrameState *sprite);
void wait_to_begin_monster_replacement(ActorRecord *entity_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor);

void create_randomly_rotated_offset_effect(ActorRecord *unused_actor, ObjectPosition *source_pos, SpriteFrameState *unused_sprite, s16 scale);

void update_hovering_monster_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void play_replacement_effect_and_restore_tint(MonsterTintTransition *task, ObjectPosition *unused_position, SpriteFrameState *sprite);
void begin_monster_attack_without_gravity_in_current_frames(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *entity);

void update_kid_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void update_kid_behavior(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
struct SpriteFrameState;

void resume_kid_behavior_after_fade_in(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite);
void resume_kid_behavior_after_interpolation(ActorRecord *body, ObjectPosition *motion, struct SpriteFrameState *sprite, ActorRecord *actor);
void update_kid_random_warp(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

extern u8 kid_backward_leap_direction_frames[];
extern ActorActionHandler kid_callbacks[3];
extern u8 kid_child_display_direction_frames[];
extern u8 kid_defeat_direction_frames[];
extern s32 kid_fade_effect_image_offsets[];
extern u8 kid_ray_sprite_source[12];
extern u8 kid_hurt_direction_frames[];

/* Trail update and its entry in the movement image. */
struct ObjectPosition;
void update_effect_trajectory_and_sprite(KidTrailParticleBody *effect, struct ObjectPosition *position, struct SpriteFrameState *sprite);

s32 project_replacement_sprite_chain(MonsterTintTransition *initial_payload, struct ObjectPosition *position, struct SpriteFrameState *sprite);

struct MonsterTintTransition;
struct ObjectPosition;

/* Linked copy of play_replacement_effect_and_restore_tint. */
void func_8017487C(struct MonsterTintTransition *, struct ObjectPosition *, struct SpriteFrameState *);

extern s16 kid_sprite_vertex_y_offset;

struct ActorRecord;
void update_kid_motion_and_facing(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* ActorRecord.action_state_flags of this monster. */
#define KID_CLIP_ENDED 0x8000 /* the hover clip ended; the other of the pair starts */

#endif
