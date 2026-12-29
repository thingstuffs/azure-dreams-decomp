#ifndef DUNGEON_MONSTER_U_BOAT_H
#define DUNGEON_MONSTER_U_BOAT_H

#include "common.h"
#include "shared/vector.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#define U_BOAT_BOB_ANGLE_STEP 0x55
#define U_BOAT_BOB_SHIFT 4

/* Monster-owned imports; preserve their registered declaration contracts. */

/* Facing, countdown, and reference position for the spawned item-action effect. */
typedef struct UBoatSpellEffectBody {
    /* PAD: Bytes 0x00-0x29, 0x2C-0x93, 0x98-0xAB keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x2A];
    s16 facing_angle;
    u8 pad_2C[0x68];
    s16 direction_index;
    s16 ticks_remaining;
    u8 pad_98[0x14];
    ObjectPosition *reference_position;
} UBoatSpellEffectBody;

/* The dark spot that turns on the floor while U-Boat is submerged: phase, fade timer and the actor it follows. */
/* UBoatDarkSpotBody.phase of update_u_boat_dark_spot. */
enum UBoatDarkSpotPhase {
    U_BOAT_SPOT_APPEAR = 0,
    U_BOAT_SPOT_STAY = 1, /* until the U-Boat surfaces, is called back, held (except while the player fuses familiars) or removed, or takes its hurt or effect-end frames */
    U_BOAT_SPOT_FADE = 2,
    U_BOAT_SPOT_FADE_TO_SIZE = 3, /* the same, with the size of its owner */
};

/* UBoatDarkSpotBody.phase of update_u_boat_scouting_dark_spot. */
enum UBoatScoutingSpotPhase {
    U_BOAT_SCOUT_SPOT_APPEAR = 0,
    U_BOAT_SCOUT_SPOT_STAY = 1, /* until the scouting ends */
    U_BOAT_SCOUT_SPOT_RETURN = 2, /* appears again where the U-Boat started */
    U_BOAT_SCOUT_SPOT_FADE = 3, /* and is removed */
    U_BOAT_SCOUT_SPOT_LEAVE = 4, /* fades where the U-Boat stopped */
    U_BOAT_SCOUT_SPOT_WAIT = 5, /* before RETURN */
};

/* tail.scratch.u_boat.phase of update_u_boat_wall_following: the way of the submerged U-Boat along the walls. */
enum UBoatWallPhase {
    U_BOAT_WALL_SEARCH = 0, /* turns to a side with a wall; if there is none, drives on until one stands in the way */
    U_BOAT_WALL_FOLLOW = 1, /* with the wall at its left side */
    U_BOAT_WALL_STOP = 2, /* at once, when it leaves the screen */
    U_BOAT_WALL_FINISH = 3, /* after 300 ticks, or when it comes back to a place where it was */
};

typedef struct UBoatDarkSpotBody {
    u8 pad_00[0x2C];
    s16 phase;
    u8 pad_2E[0x8];
    s16 ticks;
    s16 duration;
    u8 pad_3A[0x6];
    ActorRecord *owner;
    ObjectPosition *source;
    u8 pad_48[0x1A];
    SignedPair16 history[6]; /* Positions checked for repeated movement. */
} UBoatDarkSpotBody;



void update_sleeping_u_boat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

void surface_u_boat(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void update_actor_timed_tile_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);



void update_u_boat_charge_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void submerge_u_boat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_actor_visual_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);
void update_u_boat_scouting_dark_spot(UBoatDarkSpotBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

void update_u_boat_scouting(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_u_boat_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_arg);

void choose_and_execute_actor_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void create_owner_linked_directional_object(ActorRecord *owner_data, ObjectPosition *source_position, SpriteFrameState *source_sprite);
void update_actor_turn_and_action(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* Functions and data declared for other files. */
#include "dungeon/actor/callback.h"
s16 try_u_boat_attack_or_surface(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_u_boat_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
void update_u_boat_wall_following(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void begin_u_boat_attack_action(ActorRecord *body, ObjectPosition *world_pos, SpriteFrameState *sprite, ActorRecord *actor);
void begin_u_boat_surface(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, s32 unused_3, s32 requested_mode);
void begin_u_boat_spell_or_join_attack(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *action_sprite, u8 *frame_table, ActorActionHandler fallback_handler);

void advance_u_boat_turn_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_u_boat_scouting(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *entity);

void update_facing_and_spawn_sprite_on_expiry(UBoatSpellEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite);
extern u8 uboat_spell_effect_direction_frames[];
extern u8 u_boat_spell_direction_frames[];
void update_u_boat_dark_spot(UBoatDarkSpotBody *effect, ObjectPosition *position, SpriteFrameState *visual);

extern ActorActionHandler uboat_callbacks[];

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum UBoatState {
    U_BOAT_STATE_SCOUT = 0x17, /* dive, follow the walls, come up where it dived and show the floor map */
    U_BOAT_STATE_SUBMERGE = 0x18, /* dive until only the periscope is above the floor */
    U_BOAT_STATE_SURFACE = 0x19, /* come up again and take a tile */
};

#define U_BOAT_SCOUTING_FINISH_TICKS 5 /* FINISH counts down from here and ends on the update that finds 0 */

/* ActorRecord.action_phase of the scouting under the floor. */
enum UBoatScoutingPhase {
    U_BOAT_SCOUTING_SINK = 0, /* sink to the floor and create the dark spot; off screen show the map at once and go to FINISH */
    U_BOAT_SCOUTING_DIVE = 1, /* show the dive frames, for three ticks at most */
    U_BOAT_SCOUTING_RAISE_PERISCOPE = 2, /* wait three ticks, then clear the values of the scouting */
    U_BOAT_SCOUTING_SCOUT = 3, /* follow the walls with the periscope */
    U_BOAT_SCOUTING_RETURN = 4, /* go back to the start and surface, in the steps of scratch.u_boat.step */
    U_BOAT_SCOUTING_FINISH = 5, /* wait six ticks, spend MP, give control back */
};

#endif
