#ifndef DUNGEON_MONSTER_U_BOAT_H
#define DUNGEON_MONSTER_U_BOAT_H

#include "common.h"
#include "shared/vector.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#define U_BOAT_BOB_ANGLE_STEP 0x55
#define U_BOAT_BOB_SHIFT 4

/* Monster-owned imports; preserve their registered declaration contracts. */

/* Facing, countdown and reference position of the effect of the spell that U-Boat casts. */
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
    /* Reveal the map immediately when a search probe or a wall-following update detects the sprite offscreen. */
    U_BOAT_WALL_STOP = 2,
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
    ObjectPosition *owner_position;
    u8 pad_48[0x1A];
    SignedPair16 history[6]; /* Positions checked for repeated movement. */
} UBoatDarkSpotBody;

void update_sleeping_u_boat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_u_boat_surface(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_u_boat_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

void update_u_boat_charge_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
void update_u_boat_submerge(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_u_boat_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void update_u_boat_scouting_dark_spot(UBoatDarkSpotBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

void update_u_boat_scouting(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void walk_u_boat_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_arg);

void choose_u_boat_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void create_owner_linked_directional_object(ActorRecord *owner_data, ObjectPosition *source_position,
                                            SpriteFrameState *source_sprite);
void update_u_boat_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* U-Boat calls its direct handler if present, then uses the resulting action ID to select a uboat_callbacks entry. */
#include "dungeon/actor/callback.h"
s16 try_u_boat_attack_or_surface(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);

void update_carried_u_boat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_u_boat_wall_following(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor);

void begin_u_boat_attack_or_surface(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor);
void begin_u_boat_surface(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                          s32 unused_3, s32 requested_mode);
void begin_u_boat_spell_or_join_attack(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *action_sprite,
                                       u8 *frame_table, ActorActionHandler fallback_handler);

void advance_u_boat_turn_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void begin_u_boat_scouting(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                           ActorRecord *actor);

void update_facing_and_spawn_sprite_on_expiry(UBoatSpellEffectBody *body, ObjectPosition *position,
                                              SpriteFrameState *sprite);
extern u8 uboat_spell_effect_direction_frames[];
extern u8 u_boat_spell_direction_frames[];
void update_u_boat_dark_spot(UBoatDarkSpotBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

extern ActorActionHandler uboat_callbacks[];

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum UBoatState {
    /* Dive, follow walls and reveal the map, then return to the starting point and surface. Offscreen during
     * sinking, reveal the map and skip to the finish. */
    U_BOAT_STATE_SCOUT = 0x17,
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

/* Values of tail.scratch.u_boat.step (scouting return). */
enum UBoatReturnStep {
    /* U-Boat returns to its dive point, restores its facing and reappears after 16 ticks */
    U_BOAT_RETURN_RESTORE = 0,
    U_BOAT_RETURN_PAUSE = 1, /* U-Boat pauses with the periscope visible before the surface frames and sound start */
    /* When the surface animation ends or goes off screen, U-Boat centers on its tile and hovers again */
    U_BOAT_RETURN_SURFACE = 2,
};

/* Values of tail.scratch.u_boat.substep (wall search drive). */
enum UBoatDriveSubstep {
    U_BOAT_DRIVE_CHECK = 0, /* U-Boat checks whether it is off screen or facing a wall before driving on */
    U_BOAT_DRIVE_MOVE = 1, /* U-Boat moves straight for four ticks before checking ahead again */
};

/* Values of tail.scratch.u_boat.step (surface action). */
enum UBoatRiseStep {
    U_BOAT_RISE_BEGIN = 0, /* U-Boat starts the surface animation and plays the sound if on screen */
    U_BOAT_RISE_WAIT = 1, /* U-Boat resumes hovering when the timer or animation ends or the sprite goes off screen */
};

/* Values of tail.scratch.u_boat.step (wall finish). */
enum UBoatFinishStep {
    U_BOAT_FINISH_START_DELAY = 0,
    U_BOAT_FINISH_WAIT_HIDE = 1, /* U-Boat waits for the ten-tick timer to expire before hiding */
    U_BOAT_FINISH_HIDE = 2, /* Hide the periscope and signal the dark spot to fade out over twenty ticks */
    /* U-Boat waits 20 ticks for the dark spot to fade, then starts the final map delay */
    U_BOAT_FINISH_WAIT_SPOT = 3,
    /* After the second delay, show the floor map, play its cue and move on to the return trip */
    U_BOAT_FINISH_REVEAL_MAP = 4,
};

/* Values of tail.scratch.u_boat.step (wall search). */
#define U_BOAT_SEARCH_SCAN 0 /* Scan cardinal headings for a wall, then head straight if the scan finds none */

/* Values of tail.scratch.u_boat.substep (wall search scan). */
enum UBoatScanSubstep {
    /* Check visibility and facing, then follow a detected wall, turn again or begin moving forward */
    U_BOAT_SCAN_CHECK = 0,
    U_BOAT_SCAN_WAIT = 1, /* Count down the pause after a turn, then check the new heading */
    U_BOAT_SCAN_TURN = 2, /* Turn one direction step, count the turn and set a short pause */
};

/* Values of tail.scratch.u_boat.substep (wall follow). */
enum UBoatFollowSubstep {
    U_BOAT_FOLLOW_BEGIN_STEP = 0, /* U-Boat starts a turn or sets the timer for a forward move */
    U_BOAT_FOLLOW_RUN_STEP = 1, /* U-Boat continues moving or checks whether to turn again or finish the turn */
};

#endif
