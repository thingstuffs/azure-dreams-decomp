#ifndef DUNGEON_PLAYER_INPUT_H
#define DUNGEON_PLAYER_INPUT_H

#include "common.h"
#include "records/Rec_func_8008ACDC_arg0.h"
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
extern s32 familiar_turn_counters_alias[2];



/* Eight camera-relative facing entries, ending at player_push_start_frames. */
extern u8 player_wait_frames[8];

s32 has_action_input_without_modifier(void);

void handle_carrying_player_input(ActorRecord *object, ObjectPosition *aux_entity, SpriteFrameState *sprite, ActorRecord *entity);

/* The turn coordinator supplies all four actor contexts; this input step only reads actor. */
s32 update_dungeon_camera_from_pad(ActorRecord *actor, ObjectPosition *unused_motion,
    SpriteFrameState *unused_sprite, ActorRecord *unused_stats);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
#include "shared/dungeon_actor_callbacks.h"

void handle_sleeping_player_input(PlayerRecord *controller, ObjectPosition *move_state,
    SpriteFrameState *entity, ActorRecord *actor);

ActorActionHandler refresh_actor_lists_and_select_controller(
    ActorRecord *body, ObjectPosition *unused_1, SpriteFrameState *unused_2, ActorRecord *actor);

void begin_targeted_player_action(ActorRecord *action, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor);

#endif
