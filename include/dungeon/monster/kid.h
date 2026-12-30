#ifndef DUNGEON_MONSTER_KID_H
#define DUNGEON_MONSTER_KID_H

#include "shared/dungeon_effect_status.h"

#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/fade_effect.h"

void advance_stored_actor_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                               ActorRecord *actor);

void wait_hovering_monster_mp_recovery_and_restart_bob(ActorRecord *body, ObjectPosition *position,
                                                       SpriteFrameState *sprite, ActorRecord *actor);
void update_sleeping_kid(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* The spawner stands once in each load slot. */
struct ActorRecord *spawn_kid(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_kid_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_kid_leap_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *actor_sprite,
                            ActorRecord *actor);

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
void animate_effect_colors(RandomlyRotatedOffsetEffectBody *effect_state, ObjectPosition *unused_position,
                           SpriteFrameState *sprite);
void wait_to_begin_monster_replacement(ActorRecord *body, ObjectPosition *unused_position,
                                       SpriteFrameState *unused_sprite, ActorRecord *actor);

void create_randomly_rotated_offset_effect(ActorRecord *unused_actor, ObjectPosition *source_pos,
                                           SpriteFrameState *unused_sprite, s16 scale);

void update_hovering_monster_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite,
                                    ActorRecord *actor);

void play_replacement_effect_and_restore_tint(MonsterTintTransition *task, ObjectPosition *unused_position,
                                              SpriteFrameState *sprite);
void begin_monster_attack_without_gravity_in_current_frames(ActorRecord *body, ObjectPosition *position,
                                                            SpriteFrameState *sprite, ActorRecord *actor);

void update_kid_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_kid_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
struct SpriteFrameState;

void update_kid_fade_in(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);
void settle_kid_on_free_tile(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                             ActorRecord *actor);
void update_kid_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 kid_backward_leap_direction_frames[];
extern ActorActionHandler kid_callbacks[]; /* by ActorRecord.action_id */
extern u8 kid_child_display_direction_frames[];
extern u8 kid_defeat_direction_frames[];
extern s32 kid_fade_effect_image_offsets[];
extern u8 kid_ray_sprite_source[12];
extern u8 kid_hurt_direction_frames[];

struct ObjectPosition;
void update_effect_trajectory_and_sprite(BankEffectFadeBody *effect, struct ObjectPosition *position,
                                         struct SpriteFrameState *sprite);

s32 project_replacement_sprite_chain(MonsterTintTransition *initial_payload, struct ObjectPosition *position,
                                     struct SpriteFrameState *sprite);

struct MonsterTintTransition;
struct ObjectPosition;

extern s16 kid_sprite_vertex_y_offset;

struct ActorRecord;
void update_kid_motion_and_facing(struct ActorRecord *actor, struct ObjectPosition *position,
                                  struct SpriteFrameState *sprite);

/* ActorRecord.action_state_flags of this monster. */
#define KID_CLIP_ENDED 0x8000 /* the hover clip ended; the other of the pair starts */

/* BankEffectFadeBody.phase selects the update of a particle that Kid leaves behind. */
enum KidTrailParticlePhase {
    KID_TRAIL_MOVE_AND_FADE = 0, /* Follow the curved path and loop the sprite as its color fades */
    KID_TRAIL_REMOVE = 1, /* Mark the spent particle for removal on the next update */
};

#endif
