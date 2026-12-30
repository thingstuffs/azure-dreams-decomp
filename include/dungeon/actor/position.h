#ifndef DUNGEON_ACTOR_POSITION_H
#define DUNGEON_ACTOR_POSITION_H
struct ActorRecord;
/* Actor placement, motion, trail and status panel callbacks. */

#include "common.h"
#include "shared/dungeon_moving_views.h"
#include "shared/dungeon_trail_views.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"

struct LinkedGraphicTrailBody;

struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/actor/motion.h"

/* advance_actor_movement_to_tile.c */
void walk_salaman_to_tile(ActorRecord *body, struct ObjectPosition *position, SpriteFrameState *sprite,
                          struct ActorRecord *actor);

/* create_wall_of_fire_actor.c */
void *spawn_wall_of_fire(s16 spawn_kind, s16 tile_x, s16 tile_y, s16 height);

/* create_wall_of_storm_actor.c */
void *spawn_wall_of_storm(s16 spawn_kind, s16 tile_x, s16 tile_y, s16 height);

/* create_wall_of_ice_actor.c */
struct SpritePartCommand;
extern struct SpritePartCommand wall_of_ice_sprite_source;
void *spawn_wall_of_ice(s16 spawn_kind, s16 tile_x, s16 tile_y, s16 height);

/* create_rock_actor.c */
struct ActorRecord *create_rock_actor(s16 player_side, s16 tile_x, s16 tile_y, s16 spawn_height);

/* create_salaman_at_tile.c */
void *spawn_salaman(u16 tile_x, u16 tile_y, s16 height);
extern struct SpriteSourceEntry *salam_tile_actor_frames[8];
extern const u8 salam_actor_name[11] __attribute__((aligned(4)));

/* move_actor_to_destination_tile.c */
void move_actor_to_destination_tile(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                    ActorRecord *actor);

/* Body of the status panel create_actor_status_panel attaches above an actor (alloc_list_node flags 0x12):
 * update_familiar_status_panel updates it and transform_linked_quad_batches draws it, reading the first two
 * members (the command pointers and their tint words) and bit 0 of the halfword at +8 as its batch head; the creator
 * leaves that halfword zero. */
typedef struct ActorStatusPanel {
    /* 0x00 */ union CommandSlot **command_list; /* &commands[0] */
    /* 0x04 */ SpriteColor *tint_list; /* &tints[0]; tints[1] and [2] flash while hp or mp runs low */
    /* 0x08 */ u8 pad_08[8];
    /* 0x10 */ s16 mode; /* Mode 0 tracks selection. Mode 1 rotates the panel out of view before removal. */
    /* 0x12 */ u16 frame_count; /* +1 per update; its low five bits give the warning flash phase */
    /* 0x14 */ ActorRecord *actor; /* the actor whose hp, mp and action the panel shows */
    /* 0x18 */ s32 box_colors[4]; /* corner colours of the shaded backdrop command */
    /* 0x28 */ union CommandSlot *text_buffers[4]; /* text records (the first from alloc_text_record_buffer); marked for removal with the panel */
    /* 0x38 */ SpriteColor tints[6];
    /* 0x50 */ union CommandSlot *commands[6]; /* frame, hp digits, mp digits, action text, backdrop, draw mode */
} ActorStatusPanel;

typedef struct ActorStatusPanelNode {
    ObjectNodeHeader header;
    ActorStatusPanel body;
} ActorStatusPanelNode;

/* update_familiar_status_panel.c */
void update_familiar_status_panel(ActorStatusPanel *panel, ObjectPosition *position, SpriteFrameState *sprite);

/* update_position_history_and_shading.c */
void update_position_history_and_shading(struct LinkedGraphicTrailBody *obj, ObjectPosition *position,
                                         SpriteFrameState *sprite);

void update_volcano_rock(ActorRecord *, ObjectPosition *, SpriteFrameState *);
void update_wall_of_storm_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_wall_of_fire_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);

/* TransformSpellState.kind and the other wall spells supply the side argument to the wall constructors. */
enum WallSpawnKind {
    WALL_SPAWN_NONE = 0, /* Skip actor creation when the wall placement fails */
    WALL_SPAWN_PLAYER_SIDE = 1, /* Set both player-side flags on the new wall */
    WALL_SPAWN_OTHER_SIDE = 2, /* Create the wall without player-side flags */
};

#endif
