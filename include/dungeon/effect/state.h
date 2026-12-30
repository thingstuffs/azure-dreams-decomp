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

void update_pushed_manoeva_item_disguise(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                         ActorRecord *actor);
void check_player_damage_and_sleep(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor);

void spawn_opposite_offset_effect(struct ObjectPosition *source, u32 direction_bits);
void update_accelerating_fading_sprite(OppositeOffsetEffectBody *effect, ObjectPosition *position,
                                       SpriteFrameState *sprite);

s32 update_monster_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

s32 apply_weapon_hit_effects(s16 spell_id, ActorRecord *target, ActorRecord *caster);

extern u8 attached_effect_period[];
extern u8 dungeon_attached_effect_magic_blind_lead_message[];
extern u8 dungeon_attached_effect_magic_blocked_tail_message[];
extern u8 dungeon_attached_effect_magic_paralyze_lead_message[];
extern u8 dungeon_attached_effect_wand_block_lead_message[];
extern u8 dungeon_attached_effect_wand_paralyze_lead_message[];
extern u8 attached_effect_status_suffix_text[];

#endif
