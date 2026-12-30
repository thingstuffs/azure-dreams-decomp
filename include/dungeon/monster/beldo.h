#ifndef DUNGEON_MONSTER_BELDO_H
#define DUNGEON_MONSTER_BELDO_H

/* Prototypes of the functions defined in src/dungeon/monster/beldo/. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity.h"

struct ObjectNodeHeader;

typedef struct AttachedSpriteWithOffsetBody {
    /* PAD: Bytes 0x00-0x29, 0x2C-0x93, 0x96-0xAB keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x2A];
    u16 facing; /* written at creation; never read */
    u8 pad_2C[0x68];
    u16 sprite_direction; /* the owner facing at creation; never read */
    u8 pad_96[0x16];
    struct ObjectNodeHeader *owner;
    s16 previous_offset_x;
    s16 previous_offset_y;
    s16 previous_offset_z;
    s16 offset_id;
} AttachedSpriteWithOffsetBody;

/* AttachedSpriteWithOffsetBody.offset_id selects an attachment and its brightness cycle. */
enum BeldoPartOffset {
    BELDO_PART_BRIGHTEN_FIRST = 1, /* Brighten the attached part through the first half of the cycle, then dim it */
    BELDO_PART_DIM_FIRST = 2, /* Dim the attached part through the first half of the cycle, then brighten it */
};

void sync_beldo_part_to_owner(AttachedSpriteWithOffsetBody *attachment, ObjectPosition *output_pos,
                              SpriteFrameState *sprite);
void create_attached_sprite_with_offset(ActorRecord *owner_data, ObjectPosition *base_position,
                                        SpriteFrameState *sprite_template, s16 offset_id);

void walk_beldo_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_beldo_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

void update_beldo_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_queued_movement_step(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                  ActorRecord *actor);
struct ActorRecord *spawn_beldo(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_beldo_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

s32 replay_actor_direction_commands(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);
extern u8 beldo_sleep_direction_frames[];
extern u8 beldo_spell_direction_frames[8];
extern u8 beldo_hurt_direction_frames[];

void beldo_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

void start_scene_script(s32 entry_index);
void start_beldo_entry_log_playback(void);
void start_beldo_scene_unlink_familiars(void);
extern struct ActionLogEntry *beldo_entry_log_script_pointers[];

extern ActorActionHandler beldo_callbacks[];

/* Shared placement of choose_hovering_monster_move and, in the images of the older engine build,
 * step_beldo_old_toward_target. */
void func_80171BE0(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 beldo_effect_pool_script[];

void remove_scene_actor(void);
s16 return_zero_beldo_hook(ActorRecord *unused_body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                           ActorRecord *actor);
void shift_beldo_entity_tile(s32 offset_index);

/* The owner's frame_index determines when each attached part plays its sound. */
enum BeldoPartCueFrame {
    BELDO_DIM_FIRST_CUE_FRAME = 0x4, /* The part that dims first is heard at the end of this frame */
    BELDO_BRIGHTEN_FIRST_CUE_FRAME = 0xC, /* The part that brightens first is heard at the end of this frame */
};

#endif
