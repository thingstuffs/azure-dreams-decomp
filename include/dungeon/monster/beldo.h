#ifndef DUNGEON_MONSTER_BELDO_H
#define DUNGEON_MONSTER_BELDO_H

/* Prototypes of the functions defined in src/dungeon/monster/beldo/. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity.h"

struct ObjectNodeHeader;

typedef struct AttachedSpriteWithOffsetBody {
    u8 pad_00[0x2A];
    u16 facing;
    u8 pad_2C[0x68];
    u16 unk_94;
    u8 pad_96[0x16];
    struct ObjectNodeHeader *owner;
    s16 previous_offset_x;
    s16 previous_offset_y;
    s16 previous_offset_z;
    s16 offset_id;
    u8 pad_B8[0x1C];
    u32 pad_D4[4];
    u16 pad_E4[8];
    u32 pad_F4[4];
    u8 pad_104[0xE];
} AttachedSpriteWithOffsetBody;

void copy_part_state(AttachedSpriteWithOffsetBody *root, ObjectPosition *out_pos, SpriteFrameState *dst_part_arg);
void sync_beldo_part_to_owner(AttachedSpriteWithOffsetBody *root, ObjectPosition *output_pos, SpriteFrameState *sprite);
void create_attached_sprite_with_offset(ActorRecord *owner_data, ObjectPosition *base_position, SpriteFrameState *sprite_template, s16 offset_id);

void finish_beldo_tile_move(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void update_actor_movement_and_height(ActorRecord *entity_arg, ObjectPosition *motion_arg, SpriteFrameState *monster_arg);

void advance_actor_action_and_target(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_queued_movement_step(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);
void *spawn_beldo_at_tile(s16 entity_id, s32 tile_x, s16 tile_y, u16 initial_height);
void update_actor_part_brightness(AttachedSpriteWithOffsetBody *root_data, ObjectPosition *position_out, SpriteFrameState *part_out);
void update_beldo_attached_part(AttachedSpriteWithOffsetBody *root_data, ObjectPosition *position_data, SpriteFrameState *sprite);
void update_beldo_turn_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *part, ActorRecord *actor);

s32 replay_actor_direction_commands(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);
extern u8 beldo_sleep_direction_frames[];
extern u8 beldo_spell_direction_frames[8];
extern u8 beldo_hurt_direction_frames[];

void beldo_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

void reset_beldo_effect_state_for_entry(s32 entry_index);
void reset_beldo_effect_state(void);
void reset_and_release_beldo_effect_slots(void);
extern struct ActionLogEntry *beldo_entry_log_script_pointers[];

extern ActorActionHandler beldo_callbacks[];

/* Movement choice, active entity removal and effect reset in the encounter images. */
void func_80171BE0(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *state);
void func_80173A48(void);
void func_80173C30(void);

extern u8 beldo_effect_pool_script[];

void remove_beldo_active_entity(void);
s32 return_zero_beldo_hook(ActorRecord *unused_body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor_data);
void shift_beldo_entity_tile(s32 offset_index);

#endif
