#ifndef DUNGEON_ACTOR_POSITION_H
#define DUNGEON_ACTOR_POSITION_H
struct ActorRecord;
/* Prototypes of the functions defined in src/dungeon/actor/position/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "records/Rec_func_8008ACDC_arg0.h"
#include "shared/dungeon_moving_views.h"
#include "shared/dungeon_trail_views.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"

struct ActorTrailWork;
struct S_800A9E70_2;

struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"

/* advance_actor_movement_to_tile.c */
void advance_actor_movement_to_tile(ActorRecord *entity_ptr, struct ObjectPosition *input_arg_1, void *input_arg_2, struct ActorRecord *actor_ptr);

/* create_actor_at_tile.c */
void *create_actor_at_tile(s16 spawn_kind, u16 tile_x, u16 tile_y, s16 height);

/* create_actor_graphics_at_tile.c */
void *create_actor_graphics_at_tile(s16 object_kind, u16 tile_x, u16 tile_y, s16 height);

/* create_actor_sprite_at_tile.c */
struct SpritePartCommand;
extern struct SpritePartCommand actor_tile_sprite_source;
void *create_actor_sprite_at_tile(s16 object_kind, u16 tile_x, u16 tile_y, s16 height);

/* create_actor_with_tile_flags.c */
void *create_actor_with_tile_flags(s16 variant, u16 tile_x, u16 tile_y, s16 spawn_height);

/* create_player_tile_actor_at_coordinates.c */
void *create_player_tile_actor_at_coordinates(u16 tile_x, u16 tile_z, u16 height);
extern struct SpriteSourceEntry *salam_tile_actor_frames[8];
extern const u8 salam_actor_name[11] __attribute__((aligned(4)));

/* interpolate_actor_to_terrain_tile.c */
s32 interpolate_actor_to_terrain_tile(struct ActorRecord *move_state, ObjectPosition *motion, SpriteFrameState *target_tile, struct ActorRecord *height_state);

/* move_actor_to_destination_tile.c */
void move_actor_to_destination_tile(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *destination, void *context);

/* update_actor_movement_to_tile.c */
s32 update_actor_movement_to_tile(ActorRecord *move_state, struct ObjectPosition *motion, void *target_tile, ActorRecord *actor);

/* Body of the status panel create_actor_status_panel attaches above an actor (allocate_list_node flags 0x12):
 * update_attached_effect_position updates it and transform_linked_quad_batches draws it, reading the first two
 * members (the command pointers and their tint words) and bit 0 of the halfword at +8 as its batch head; the creator
 * leaves that halfword zero. */
typedef struct ActorStatusPanel {
    /* 0x00 */ void **command_list; /* &commands[0] */
    /* 0x04 */ SpriteColor *tint_list; /* &tints[0]; tints[1] and [2] flash while hp or mp runs low */
    /* 0x08 */ u8 pad_08[8];
    /* 0x10 */ s16 mode; /* 0 while the actor stays selected, 1 while the panel slides away, then it is removed */
    /* 0x12 */ u16 frame_count; /* +1 per update; its low five bits give the warning flash phase */
    /* 0x14 */ ActorRecord *actor; /* the actor whose hp, mp and action the panel shows */
    /* 0x18 */ s32 box_colors[4]; /* corner colours of the shaded backdrop command */
    /* 0x28 */ void *text_buffers[4]; /* text records (the first from allocate_text_record_buffer); marked for removal with the panel */
    /* 0x38 */ SpriteColor tints[6];
    /* 0x50 */ void *commands[6]; /* frame, hp digits, mp digits, action text, backdrop, draw mode */
} ActorStatusPanel;

/* update_attached_effect_position.c */
void update_attached_effect_position(ActorStatusPanel *object, ObjectPosition *position, SpriteFrameState *anim_state);

/* update_position_history_and_shading.c */
void update_position_history_and_shading(struct ActorTrailWork *obj, ObjectPosition *coords_out, SpriteFrameState *rgb);

void D_800D20D8(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
void D_800D4158(ActorRecord *, ObjectPosition *, SpriteFrameState *);
void advance_actor_status_turn_second(ActorRecord *actor, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *state);
void process_actor_status_transitions(ActorRecord *actor, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *state);

#endif
