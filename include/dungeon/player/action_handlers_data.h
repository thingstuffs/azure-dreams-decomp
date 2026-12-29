#ifndef DUNGEON_PLAYER_ACTION_HANDLERS_DATA_H
#define DUNGEON_PLAYER_ACTION_HANDLERS_DATA_H

#include "common.h"
#include "shared/entity.h"

/* The player's action ID selects a handler that receives the player body, position, sprite and actor. */
extern ActorActionHandler player_action_handlers[];

void update_player_pickup_pause(PlayerRecord *player, ObjectPosition *unused_position,
                                struct SpriteFrameState *unused_sprite, ActorRecord *unused_actor);
void update_player_frog_sleep(ActorRecord *body, ObjectPosition *unused_position,
                               struct SpriteFrameState *unused_sprite, ActorRecord *actor);

/* ActorRecord.action_phase of PLAYER_STATE_FAMILIAR_CHANGE. */
enum FamiliarChangePhase {
    FAMILIAR_CHANGE_BEGIN = 0, /* start */
    FAMILIAR_CHANGE_RECALL = 1, /* recall */
    FAMILIAR_CHANGE_MESSAGE = 2, /* message */
    FAMILIAR_CHANGE_LOAD = 3, /* load */
    FAMILIAR_CHANGE_UPLOAD = 4, /* upload */
    FAMILIAR_CHANGE_CREATE = 5, /* create */
    FAMILIAR_CHANGE_STEP = 6, /* step on */
    FAMILIAR_CHANGE_HOLD = 7, /* hold */
    FAMILIAR_CHANGE_FINISH = 8, /* give control back */
    FAMILIAR_CHANGE_DONE = 9, /* nothing */
};

/* ActorRecord.action_phase of PLAYER_STATE_SUMMON_FAMILIAR. */
enum FamiliarSummonPhase {
    SUMMON_BEGIN = 0, /* start */
    SUMMON_REQUEST = 1, /* ask for sprite and code */
    SUMMON_UPLOAD = 2, /* upload */
    SUMMON_CREATE = 3, /* create the familiar */
    SUMMON_HOLD = 4, /* hold */
    SUMMON_END_POSE = 5, /* end the pose */
    SUMMON_FINISH = 6, /* give control back */
};

/* ActorRecord.action_phase of PLAYER_STATE_FLOOR_EXIT. */
enum FloorExitPhase {
    FLOOR_EXIT_BEGIN = 0, /* start the effect */
    FLOOR_EXIT_NEXT_FLOOR = 1, /* wait 61 frames, save the state and raise the floor number (a demo floor goes to the title instead) */
    FLOOR_EXIT_CLOSE_VIEW = 2, /* cover the view */
    FLOOR_EXIT_OPEN_MENU = 3, /* open the menu */
    FLOOR_EXIT_WAIT_MENU = 4, /* Request the current scene when the menu is marked for removal. */
    FLOOR_EXIT_LEAVE_TOWER = 0x10, /* leave the tower */
    FLOOR_EXIT_DONE = 0x11, /* nothing */
};

/* ActorRecord.action_phase of PLAYER_STATE_DODGE. */
enum HopReturnPhase {
    HOP_RETURN_WAIT = 0, /* wait */
    HOP_RETURN_OUT = 1, /* hop out */
    HOP_RETURN_PAUSE = 2, /* pause */
    HOP_RETURN_BACK = 3, /* hop back */
    HOP_RETURN_FINISH = 4, /* give control back */
};

/* ActorRecord.action_id of the player: entries of player_action_handlers that differ from enum ActorState. */
enum PlayerActionState {
    PLAYER_STATE_LEVEL_UP = 9, /* level-up pose */
    PLAYER_STATE_LANDING = 0x16, /* recover after landing */
    PLAYER_STATE_IDLE_POSE = 0x17, /* pose after a long time without input */
    PLAYER_STATE_PUSH = 0x18, /* push the actor ahead */
    PLAYER_STATE_MENU = 0x19, /* dungeon menu is open */
    PLAYER_STATE_JUMP = 0x1A, /* jump */
    PLAYER_STATE_LIFT = 0x1B, /* lift an object or hold up an item */
    PLAYER_STATE_WAIT_TURN = 0x1C, /* pass a turn */
    PLAYER_STATE_CARRY_WALK = 0x1D, /* walk while carrying */
    PLAYER_STATE_CARRY_STEP = 0x1E, /* step to another height while carrying */
    PLAYER_STATE_PUT_DOWN = 0x1F, /* put the carried object down */
    PLAYER_STATE_THROW = 0x20, /* throw the carried object */
    PLAYER_STATE_EAT = 0x21, /* eat an item */
    PLAYER_STATE_HATCH_EGG = 0x22, /* use up the held egg until its monster hatches */
    PLAYER_STATE_PICKUP = 0x23, /* pause after picking up */
    PLAYER_STATE_WAKE_MONSTERS = 0x24, /* wake the monsters nearby */
    PLAYER_STATE_FLOOR_EXIT = 0x25, /* leave the floor */
    PLAYER_STATE_FAMILIAR_CHANGE = 0x26, /* call out or recall a familiar */
    PLAYER_STATE_FAMILIAR_COMMAND = 0x27, /* choose a familiar command */
    PLAYER_STATE_FUSE_FAMILIARS = 0x28, /* make one familiar of the two */
    PLAYER_STATE_ITEM_TARGET = 0x29, /* Wait for the target menu to close, then resume normal or carrying input. */
    PLAYER_STATE_DODGE = 0x2A, /* dodge an attack: turn to the attacker, hop aside and return */
    /* Run the pending item effect until it succeeds, then end the turn or hold. Return magic can skip straight to
     * the hold. */
    PLAYER_STATE_ITEM_EFFECT = 0x2B,
    PLAYER_STATE_USE_ITEM = 0x2C, /* show the item, then use it */
    PLAYER_STATE_DIRECTED_POSE = 0x2E, /* turn to the camera, then play the given frames */
    PLAYER_STATE_SUMMON_FAMILIAR = 0x31, /* summon a familiar */
    PLAYER_STATE_FROG_IDLE = 0x32, /* frog form: standing idle */
    PLAYER_STATE_FROG_LANDING = 0x34, /* frog form: recover after landing */
    PLAYER_STATE_FROG_WALK = 0x35, /* frog form: walk to the next tile */
    PLAYER_STATE_FROG_HOP_TO_TILE = 0x36, /* frog form: hop to the next tile */
    PLAYER_STATE_FROG_ATTACK = 0x37, /* frog form: attack */
    PLAYER_STATE_FROG_JUMP = 0x38, /* frog form: jump on the spot */
    PLAYER_STATE_FROG_HIT = 0x39, /* frog form: take a hit */
    PLAYER_STATE_FROG_ASLEEP = 0x3A, /* frog form: asleep */
};

/* ActorRecord.action_phase of PLAYER_STATE_PUSH. */
enum PlayerPushPhase {
    /* Play the blocked push in place. A change of direction with action input can interrupt it. */
    PLAYER_PUSH_IN_VAIN = 0,
    PLAYER_PUSH_LEAN = 0x10, /* lean on the actor ahead for four ticks, then tell it to move */
    PLAYER_PUSH_SHOVE = 0x11, /* wait for the push frames */
    PLAYER_PUSH_MOVE = 0x12, /* walk behind the pushed actor */
    PLAYER_PUSH_SETTLE = 0x13, /* stop at the tile centre */
};

/* ActorRecord.action_phase of PLAYER_STATE_IDLE_POSE. */
enum IdlePosePhase {
    IDLE_POSE_WAIT_FRAMES = 0, /* Start the idle pose when the current animation ends or the player is off screen. */
    IDLE_POSE_HOLD = 1, /* hold the pose until a button is pressed */
    IDLE_POSE_LEAVE = 2, /* leave the pose; an action started by input ends it at once */
};

/* ActorRecord.action_phase of PLAYER_STATE_DIRECTED_POSE. */
enum DirectedPosePhase {
    DIRECTED_POSE_TURN = 0, /* turn until the player faces the camera */
    DIRECTED_POSE_POSE = 1, /* wait for the pose, then create the effect (a scripted scene goes to DIRECTED_POSE_HOLD_POSE or gives control back instead) */
    /* Off screen or with fewer than two actions pending, run any saved item effect or return control. */
    DIRECTED_POSE_WAIT_ACTIONS = 2,
    DIRECTED_POSE_HOLD_POSE = 0x10, /* in a scripted scene, hold the pose until the ticks end */
};

/* ActorRecord.action_phase of PLAYER_STATE_FROG_ATTACK. */
enum FrogAttackPhase {
    FROG_ATTACK_LEAP = 0, /* jump toward the tile ahead */
    FROG_ATTACK_STRIKE = 1, /* do the damage after three ticks (off screen at once; none when special_attack is set), then wait for the frames or the ground */
    FROG_ATTACK_LAND = 2, /* wait for the ground */
    FROG_ATTACK_RECOVER = 3, /* Start the return glide when the frames finish or the player is off screen. */
    FROG_ATTACK_RETURN = 4, /* glide back to the tile centre and end the turn */
};

/* ActorRecord.action_phase of PLAYER_STATE_FROG_JUMP. */
enum FrogJumpPhase {
    FROG_JUMP_WAIT = 0, /* wait for the ticks, then jump */
    FROG_JUMP_AIRBORNE = 1, /* wait for the ground */
    FROG_JUMP_FINISH = 2, /* wait for the frames and other actions, then give control back */
};

/* ActorRecord.action_phase of PLAYER_STATE_EAT. */
enum PlayerEatPhase {
    PLAYER_EAT_BEGIN = 0, /* start the animation */
    PLAYER_EAT_MESSAGE = 1, /* show the message */
    PLAYER_EAT_FINISH = 2, /* once the frames have ended or the player is off the screen, start the effect of a pending item or give control back */
};

/* ActorRecord.action_phase of PLAYER_STATE_JUMP. */
enum PlayerJumpPhase {
    PLAYER_JUMP_TAKE_OFF = 0, /* take off */
    PLAYER_JUMP_AIRBORNE = 1, /* fly until the ground is reached */
    PLAYER_JUMP_RECOVER = 2, /* wait for the end of the landing frames */
};

/* ActorRecord.action_phase of PLAYER_STATE_LANDING. */
enum PlayerLandingPhase {
    PLAYER_LANDING_TOUCH_DOWN = 0, /* reach the floor */
    PLAYER_LANDING_START = 1, /* when carrying, give control back; else set the landing frames, paused */
    /* Wait out the timer, then resume the frames. Restore control on animation completion, off screen or on action
     * input without a modifier. */
    PLAYER_LANDING_RECOVER = 2,
};

/* ActorRecord.action_phase of PLAYER_STATE_THROW. */
enum PlayerThrowPhase {
    PLAYER_THROW_JUMP = 0, /* leap */
    PLAYER_THROW_RELEASE = 1, /* let the object go */
    PLAYER_THROW_LAND = 2, /* wait until the player lands */
    PLAYER_THROW_FINISH = 3, /* give control back */
};

/* ActorRecord.action_phase of PLAYER_STATE_ITEM_EFFECT. */
enum PlayerItemEffectPhase {
    PLAYER_ITEM_EFFECT_RUN = 0, /* run the effect of the kept item until it succeeds */
    PLAYER_ITEM_EFFECT_END_TURN = 1, /* end the turn, give control back */
    PLAYER_ITEM_EFFECT_RUN_AND_HOLD = 0x10, /* run the effect, then go to HOLD */
    PLAYER_ITEM_EFFECT_HOLD = 0x11, /* advance_category_action_callback has no branch for it: the player holds */
};

/* ActorRecord.action_phase tracks a lift attempt while the player is in PLAYER_STATE_LIFT. */
enum PlayerLiftPhase {
    PLAYER_LIFT_BEGIN = 0, /* Start of a lift, until the target resists or the strain frame is reached */
    /* Shake a resisting target until it breaks free or hold the strained pose before refusing the lift */
    PLAYER_LIFT_STRUGGLE = 1,
    PLAYER_LIFT_RECOVER = 2, /* Spend the turn and restore normal input after the carried actor breaks free */
};

#endif
