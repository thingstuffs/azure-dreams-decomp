#ifndef DUNGEON_PLAYER_INPUT_H
#define DUNGEON_PLAYER_INPUT_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Four words copied from the previous dungeon turn status. */
typedef struct DungeonActivitySnapshot {
    u32 activity_counts;
    void *active_actor;
    struct ObjectNodeHeader *pending_display_owner;
    s16 pending_trap_count;
    s16 pad_0E;
} DungeonActivitySnapshot;

extern DungeonActivitySnapshot previous_dungeon_activity_snapshot;
extern s32 familiar_hp_regen_accumulators[2];

/* Eight camera-relative facing entries, ending at player_push_start_frames. */
extern u8 player_wait_frames[8];

s16 has_action_input_without_modifier(void);

void handle_carrying_player_input(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                  ActorRecord *actor);

/* The turn coordinator supplies all four actor contexts; this input step only reads actor. */
s32 update_dungeon_camera_from_pad(ActorRecord *body, ObjectPosition *unused_position,
                                   SpriteFrameState *unused_sprite, ActorRecord *unused_actor);

#include "shared/dungeon_actor_callbacks.h"

void handle_sleeping_player_input(PlayerRecord *controller, ObjectPosition *motion,
                                  SpriteFrameState *sprite, ActorRecord *actor);

PlayerActionHandler advance_turn_fractions_and_set_input_handler(
    ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor);

void begin_player_familiar_fusion(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                                  ActorRecord *actor);

/* The action code (the LOG_ACTION_CODE_MASK bits) of the action log entry last played back, 0 while the player gives
 * the input. */
extern u8 active_actor_command_code;

#endif
