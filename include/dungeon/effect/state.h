#ifndef DUNGEON_EFFECT_STATE_H
#define DUNGEON_EFFECT_STATE_H
struct ObjectPosition;

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

typedef struct {
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
    u8 pad_0C[2];
    s16 lifetime;
    s16 acceleration_step;
    u8 pad_12[2];
    s16 red_step;
    s16 green_step;
    s16 blue_step;
} OppositeOffsetEffectBody;




void advance_linked_actor_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void check_player_damage_and_sleep(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);



void spawn_opposite_offset_effect(struct ObjectPosition *source, u32 direction_bits);
void update_accelerating_fading_sprite(OppositeOffsetEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);

s32 update_hop_and_shrink_callback(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* Functions and data declared for other files. */
s32 apply_weapon_hit_effects(s16 tile_index, ActorRecord *target, ActorRecord *caster);

extern u8 attached_effect_period[];
extern u8 dungeon_attached_effect_magic_blind_lead_message[];
extern u8 dungeon_attached_effect_magic_blocked_tail_message[];
extern u8 dungeon_attached_effect_magic_paralyze_lead_message[];
extern u8 dungeon_attached_effect_wand_block_lead_message[];
extern u8 dungeon_attached_effect_wand_paralyze_lead_message[];
extern u8 attached_effect_status_suffix_text[];

#endif
