#ifndef DUNGEON_MONSTER_DEATH_H
#define DUNGEON_MONSTER_DEATH_H
#include "shared/sprite_part_command.h"

/* Prototypes of the functions defined in src/dungeon/monster/death/. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/actor/callback.h"
/* Body of the 0x211 node created by create_parent_return_effect. */
typedef struct ParentReturnEffectBody {
    s32 base_color; /* the packed colour word; the fade reads its red, green and blue bytes */
    SpriteColor color; /* the faded colour; the fourth byte is not written */
    s32 output_color;
    u8 unk_0C[0x8];
    s16 unk_14;
    u8 unk_16[0x1C];
    s16 fade_level;
    u8 unk_34[0x2];
    s16 target_x;
    s16 target_y;
    u16 target_z;
    u8 unk_3C[0x4];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
} ParentReturnEffectBody;


extern SpritePartTexture death_spell_effect_sprite_source;

/* Body of the 0x212 node cast_death_targeted_spell creates; update_shrinking_fading_death_effect scales its base colour
 * by the ticks gone over the duration (the colour grows from 0 to the base) while the sprite shrinks. */
typedef struct DeathShrinkFadeBody {
    u8 pad_00[0x2];
    u8 base_red;
    u8 base_green;
    u8 base_blue;
    u8 pad_05[0x15];
    s16 ticks_left;
    s16 duration;
    u8 pad_1E[0xA];
    SpritePartTexture sprite_source;
} DeathShrinkFadeBody;









void advance_effect_toward_target(ParentReturnEffectBody *effect, ObjectPosition *position);
void update_death_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);



void wait_death_mp_and_animate(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *entity);

void update_death_hop_and_shrink(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* Directional frame entries; the full allocation extent is not inferred. */
extern u8 death_defeat_direction_frames[];

struct PointRecord;
s32 build_projected_tile_packets(struct PointRecord *item_data, ObjectPosition *coords, SpriteFrameState *unused_sprite);

/* Functions and data declared for other files. */
struct ObjectNodeHeader;
void create_parent_return_effect(struct ObjectNodeHeader *parent_obj, s16 effect_param, s32 initial_value, s16 duration, s16 offset_x, s16 offset_y, s16 offset_z);
void spawn_parent_offset_random_motion_effect(struct ObjectNodeHeader *parent_arg, register s16 effect_param_arg, register s32 state_value_arg, register s32 unused_arg, register s32 offset_x_arg, register s32 offset_y_arg, register s32 offset_z_arg);

void advance_entity_path_state(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_death_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 try_death_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void dispatch_death_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 death_leap_windup_direction_frames[8];
/* The update of the shrinking particle of Death's spell, and Death's motion and facing update. */
void update_shrinking_fading_death_effect(DeathShrinkFadeBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void update_death_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

extern ActorActionHandler death_callbacks[];

#endif
