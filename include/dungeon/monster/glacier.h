#ifndef DUNGEON_MONSTER_GLACIER_H
#define DUNGEON_MONSTER_GLACIER_H

#include "common.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Body of the 0x212 pushing effect create_facing_offset_object allocates (its update runs update_pushing_effect):
 * the effect's phase and timer, the direction index it advances along, the actor that owns it, the actor nodes it
 * pushes (find_eligible_actor_on_tile and find_species_actor_on_tile return a node) and the tile it works on. */
typedef struct GlacierPushEffectBody {
    u8 pad_00[0x16];
    u16 phase;
    u8 pad_18[2];
    u16 angle_copy;
    s16 direction;
    u16 timer;
    u8 pad_20[6];
    s16 unk_26;
    ActorRecord *owner;
    struct ObjectNodeHeader *primary;
    struct ObjectNodeHeader *secondary;
    SpritePartTexture sprite_source;
    u8 pad_40[0xC];
    s8 tile_x;
    s8 tile_y;
} GlacierPushEffectBody;

/* Body of the 0x212 particles created during Glacier's forward-tile action. */
typedef struct CollidingSpriteParticleBody {
    u8 unk_00[0x14];
    s16 contacted_ground;
    u8 unk_16[0x8];
    s16 remaining;
    u16 animation_tick;
    u8 unk_22[0x2E];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
} CollidingSpriteParticleBody;

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 glacier_direction_frames[];




void update_glacier_hit_recoil(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *target, ActorRecord *actor);



void update_action_and_check_forward_tile(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *entity);



void update_glacier_hop_animation(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void update_glacier_actor_behavior(ActorRecord *actor_arg, ObjectPosition *context_arg, SpriteFrameState *sprite_arg, ActorRecord *stats_arg);

/* Callback entry points. */
struct DirectionalEffectBody;
void advance_particle_with_collision(struct DirectionalEffectBody *motion, ObjectPosition *position, SpriteFrameState *update_arg);
void update_glacier_actor(ActorRecord *entity_arg, ObjectPosition *motion_arg, SpriteFrameState *monster_arg);

struct SelectedItemActionEffectBody;
void update_relative_depth_and_expire(struct SelectedItemActionEffectBody *state, ObjectPosition *position, SpriteFrameState *entity);

void advance_glacier_spell_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void set_action_sprite_frame(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void spawn_brief_directional_particle(GlacierPushEffectBody *source, ObjectPosition *origin, SpriteFrameState *unused);
void spawn_directional_particle(GlacierPushEffectBody *source, ObjectPosition *origin, SpriteFrameState *unused_sprite);

struct ObjectNodeHeader *find_eligible_actor_on_tile(ActorRecord *current, s32 wanted_24, s32 wanted_25, s32 height_center);

void grow_terrain_colliding_sprite(CollidingSpriteParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

void glacier_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void glacier_object_callback_2(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_801708D4(struct SelectedItemActionEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void D_80170B48(CollidingSpriteParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

extern ActorActionHandler glacier_callbacks[];

struct ObjectNodeHeader *find_species_actor_on_tile(ActorRecord *body, u16 key_a, u16 key_b, s16 range_center);
void create_facing_offset_object(ActorRecord *owner, ObjectPosition *position, SpriteFrameState *sprite);
#endif
