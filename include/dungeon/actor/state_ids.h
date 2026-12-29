#ifndef DUNGEON_ACTOR_STATE_IDS_H
#define DUNGEON_ACTOR_STATE_IDS_H

/* ActorRecord.action_id selects an entry of the actor's callback table. These entries do the same in the tables of
 * the monsters and, up to 21, in the player's table where that has an entry; from 23 up each table has its own.
 * Exceptions: 8 of the large Beldo queues a transition script and removes nothing, 8 of Ghosh brightens the scene and
 * goes back to its turn routine until the end script starts (resume_ghosh_action_when_idle), 0xD of Dreamin does nothing,
 * 0xE of the small Beldo queues a script on a button press and its 0x11 is empty. */
enum ActorState {
    ACTOR_STATE_ARRIVE = 0, /* a called party member hops to its tile and grows to full size */
    ACTOR_STATE_RECALL = 1, /* a leaving party member hops to the player and shrinks away */
    ACTOR_STATE_REMOVAL = 2, /* wait for its turn, then leave the floor */
    ACTOR_STATE_SETTLE = 3, /* slide in a few frames to the free tile just chosen for it, off a tile that is taken */
    ACTOR_STATE_RANDOM_WARP = 4, /* spin and warp to another tile; a monster outside the party is removed */
    ACTOR_STATE_OUT_OF_MP = 5, /* out of MP: wait until MP returns */
    ACTOR_STATE_RECOIL = 7, /* recoil from a hit */
    ACTOR_STATE_DEFEAT = 8, /* defeated: play the defeat and remove */
    ACTOR_STATE_PUSHED = 0xA, /* pushed to the next tile */
    ACTOR_STATE_CARRIED = 0xB, /* held up by the player */
    ACTOR_STATE_THROWN = 0xC, /* in flight after a throw */
    ACTOR_STATE_ASLEEP = 0xD, /* asleep: wait until the effect ends or a hit */
    ACTOR_STATE_NO_OP = 0xE,
    ACTOR_STATE_WALK = 0xF, /* walk to the next tile */
    ACTOR_STATE_HOP_TO_TILE = 0x10, /* hop or step to the next tile */
    ACTOR_STATE_ATTACK = 0x11, /* melee attack */
    ACTOR_STATE_SPELL = 0x12, /* cast a spell or use an ability */
    ACTOR_STATE_FADE_IN = 0x13, /* appear by fading in */
    ACTOR_STATE_FADE_OUT = 0x14, /* fade out, then remove */
    ACTOR_STATE_FLOOR_TRAP = 0x15, /* spring the floor trap on the tile */
    ACTOR_STATE_FALL = 0x16, /* monsters only: fall until the floor is reached */
    ACTOR_STATE_NONE = 0xFF, /* just created, no action chosen; the turn handler stores an action before the table is read */
};

/* ActorRecord.action_id in routines that the banks of several monsters share. The value is the first entry after those
 * of enum ActorState; a monster with another action there names it in an enum of its own. */
enum SharedMonsterState {
    MONSTER_STATE_REPLACEMENT = 0x17, /* replaced by another monster; Snowman has it at 0x18, in a routine of its own */
    MONSTER_STATE_SPECIAL_ACTION = 0x17, /* Saber and Snowman break what is on the tile ahead, Glacier makes ice there */
};

/* ActorRecord.action_phase of ACTOR_STATE_ATTACK. */
enum ActorAttackPhase {
    ACTOR_ATTACK_STEP_ON = 0, /* only step on to the next phase, in one routine after a flag bit is set */
    ACTOR_ATTACK_WIND_UP = 1, /* wind up; off screen do the damage at once */
    ACTOR_ATTACK_STRIKE = 2, /* do the damage */
    ACTOR_ATTACK_FINISH = 3, /* end the animation, spend MP, give control back */
};

/* ActorRecord.action_phase of ACTOR_STATE_SPELL for the monsters that hold a pose before they let the spell go. */
enum ActorChargedSpellPhase {
    ACTOR_CHARGED_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty (Manoeva then only returns) */
    ACTOR_CHARGED_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    ACTOR_CHARGED_SPELL_CHARGE = 2, /* hold the pose for a count, or play the first frames */
    ACTOR_CHARGED_SPELL_RELEASE = 3, /* let the spell go at a frame */
    /* Finish the pose and return to the turn handler once the spell has also finished. */
    ACTOR_CHARGED_SPELL_FINISH = 4,
};

/* ActorRecord.action_phase of the action with which Saber and Snowman break what is on the tile ahead. */
enum ActorBreakObstaclesPhase {
    ACTOR_BREAK_OBSTACLES_BEGIN = 0, /* stop and set the ticks */
    ACTOR_BREAK_OBSTACLES_STRIKE = 1, /* Prepare the attack, then damage actors or break obstacles on the tile ahead. */
    ACTOR_BREAK_OBSTACLES_PLAY_OUT = 2, /* Wait for the animation to finish unless offscreen. */
    ACTOR_BREAK_OBSTACLES_FINISH = 3, /* spend MP, give control back */
};

/* ActorRecord.action_phase of ACTOR_STATE_DEFEAT. */
enum ActorDefeatPhase {
    ACTOR_DEFEAT_WAIT = 0, /* wait for other actions */
    ACTOR_DEFEAT_ANNOUNCE = 1, /* message and sound */
    ACTOR_DEFEAT_PLAY_OUT = 2, /* wait for the end of the defeat frames */
    ACTOR_DEFEAT_FADE_OUT = 3, /* fade, give experience, remove */
};

/* ActorRecord.action_phase of ACTOR_STATE_DEFEAT for the monsters that fade out in place. */
enum ActorFadeDefeatPhase {
    ACTOR_FADE_DEFEAT_WAIT = 0, /* wait for other actions */
    ACTOR_FADE_DEFEAT_BEGIN = 1, /* message, held item or sound; set the ticks */
    ACTOR_FADE_DEFEAT_FADE_OUT = 2, /* fade, give experience, remove */
    ACTOR_FADE_DEFEAT_SPIRAL = 3, /* spiral into the player and shrink (only update_actor_defeat_removal; nothing stores this value for it) */
};

/* ActorRecord.action_phase of ACTOR_STATE_FLOOR_TRAP. */
enum ActorFloorTrapPhase {
    ACTOR_FLOOR_TRAP_SPRING = 0, /* wait for the turn of the actor, then spring the trap */
    ACTOR_FLOOR_TRAP_DONE = 1, /* the trap has run; the caller goes on */
};

/* ActorRecord.action_phase of ACTOR_STATE_SPELL with a phase that lets the spell go. */
enum ActorHeldSpellPhase {
    ACTOR_HELD_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    ACTOR_HELD_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    ACTOR_HELD_SPELL_RELEASE = 2, /* wait for a count, a frame or the end of the frames, then let the spell go */
    /* Finish any remaining pose, skipping the animation wait offscreen. Return control once the action slot is free. */
    ACTOR_HELD_SPELL_FINISH = 3,
};

/* ActorRecord.action_phase of ACTOR_STATE_DEFEAT for the monsters that jump first. */
enum ActorHopDefeatPhase {
    ACTOR_HOP_DEFEAT_JUMP = 0, /* jump */
    ACTOR_HOP_DEFEAT_FALL = 1, /* fall */
    ACTOR_HOP_DEFEAT_ANNOUNCE = 2, /* message */
    ACTOR_HOP_DEFEAT_PLAY_OUT = 3, /* wait for the end of the defeat frames */
    ACTOR_HOP_DEFEAT_FADE_OUT = 4, /* fade, give experience, remove */
};

#define HOP_FRAMES 5 /* start of the countdown, one a frame, of the common hop to the next tile; Nyuel hops in 6 and Golem in 7 */

/* ActorRecord.action_phase of ACTOR_STATE_HOP_TO_TILE. */
enum ActorHopPhase {
    ACTOR_HOP_TAKE_OFF = 0, /* leave the ground */
    ACTOR_HOP_AIRBORNE = 1, /* in the air */
    ACTOR_HOP_LAND = 2, /* stop at the tile centre */
    ACTOR_HOP_RECOVER = 3, /* stand again (only in routines with four phases) */
};

/* ActorRecord.action_phase of the hops of the player to the next tile: a normal, a low and a high one.
 * Before the take-off update_player_hop_to_tile waits for its ticks, the others wait for the end of the frames. */
enum PlayerHopPhase {
    PLAYER_HOP_BEGIN = 0, /* wait, then take off with speed 0x100000 */
    PLAYER_HOP_MOVE = 1, /* glide to the tile centre */
    PLAYER_HOP_LOW_BEGIN = 8, /* wait, then take off with speed 0x80000 */
    PLAYER_HOP_LOW_MOVE = 9, /* glide to the tile centre */
    PLAYER_HOP_HIGH_BEGIN = 10, /* wait, then take off with speed 0x140000 */
    PLAYER_HOP_HIGH_MOVE = 11, /* glide to the tile centre */
    PLAYER_HOP_HIGH_LAND = 12, /* wait for the end of the landing frames */
};

/* ActorRecord.action_phase of the sleep of the player. */
enum PlayerSleepPhase {
    PLAYER_SLEEP_BEGIN = 0, /* Wait for the current frames to end unless offscreen or in frog form. */
    PLAYER_SLEEP_WAIT = 1, /* wait asleep, pass the turns */
    PLAYER_SLEEP_WAKE = 2, /* get up, give control back (update_player_frog_sleep does not wait for the frames) */
};

/* ActorRecord.action_phase of ACTOR_STATE_SPELL for the monsters that let the spell go only in the last phase. */
enum ActorLateSpellPhase {
    ACTOR_LATE_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    ACTOR_LATE_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    ACTOR_LATE_SPELL_WAIT_FRAMES = 2, /* wait for a frame or the end of the frames, then create an effect or start the next frames */
    /* Release the spell and finish the pose. Return control when the action slot is free. */
    ACTOR_LATE_SPELL_FINISH = 3,
};

/* ActorRecord.action_phase of the attacks that end with phase 0xFF. */
enum ActorLongAttackPhase {
    ACTOR_LONG_ATTACK_WIND_UP = 0, /* set the attack frames; off screen do the damage at once */
    ACTOR_LONG_ATTACK_STRIKE = 1, /* do the damage */
    ACTOR_LONG_ATTACK_FINISH = 0xFF, /* end the animation, spend MP, give control back */
};

/* ActorRecord.action_phase of the attacks with three phases. */
enum ActorQuickAttackPhase {
    ACTOR_QUICK_ATTACK_WIND_UP = 0, /* wind up; off screen do the damage at once */
    ACTOR_QUICK_ATTACK_STRIKE = 1, /* do the damage */
    ACTOR_QUICK_ATTACK_FINISH = 2, /* end the animation, spend MP, give control back */
};

/* ActorRecord.action_phase of the random warp. The actor turns all the time. */
enum ActorRandomWarpPhase {
    ACTOR_RANDOM_WARP_BEGIN = 0, /* keep the facing */
    ACTOR_RANDOM_WARP_RISE = 1, /* rise from the old tile until the ticks end; an actor outside the party is then removed */
    ACTOR_RANDOM_WARP_FALL = 2, /* fall on the new tile */
    ACTOR_RANDOM_WARP_TURN_BACK = 3, /* turn on until the old facing is reached (only the player) */
};

/* ActorRecord.action_phase of ACTOR_STATE_RECOIL for the monsters that wait before they slide. */
enum ActorRecoilDelayPhase {
    ACTOR_RECOIL_DELAY_HIT = 0, /* apply the damage; off screen go to SETTLE */
    ACTOR_RECOIL_DELAY_WAIT = 1, /* wait a few frames */
    ACTOR_RECOIL_DELAY_SLIDE = 2, /* slide away and slow down */
    ACTOR_RECOIL_DELAY_SETTLE = 3, /* glide back and stop at the tile centre */
};

/* ActorRecord.action_phase of ACTOR_STATE_RECOIL for the monsters that stay on their tile. */
enum ActorRecoilInPlacePhase {
    ACTOR_RECOIL_IN_PLACE_HIT = 0, /* apply the damage; off screen go to SETTLE */
    ACTOR_RECOIL_IN_PLACE_WAIT = 1, /* wait for the timer or the end of the frames */
    ACTOR_RECOIL_IN_PLACE_SETTLE = 2, /* stop at the tile centre */
};

/* ActorRecord.action_phase of ACTOR_STATE_RECOIL for the monsters that slide in two phases. */
enum ActorRecoilLongPhase {
    ACTOR_RECOIL_LONG_HIT = 0, /* apply the damage and start; off screen go to SETTLE */
    ACTOR_RECOIL_LONG_SLIDE = 1, /* slide until the running frames or a count of 8 end */
    ACTOR_RECOIL_LONG_SLIDE_AGAIN = 2, /* set the hit frames and slide on, in some routines back, until they end */
    ACTOR_RECOIL_LONG_SETTLE = 3, /* stop at the tile centre */
};

/* ActorRecord.action_phase of ACTOR_STATE_RECOIL. */
enum ActorRecoilPhase {
    ACTOR_RECOIL_HIT = 0, /* apply the damage and start; off screen go to SETTLE (Zu does not) */
    ACTOR_RECOIL_SLIDE = 1, /* slide, in some routines away and back */
    ACTOR_RECOIL_SETTLE = 2, /* stop at the tile centre */
};

/* Recoil phases for monsters that move away from their tile centre and glide back. */
enum ActorRecoilReturnPhase {
    ACTOR_RECOIL_RETURN_HIT = 0, /* apply the damage; off screen go to SETTLE */
    ACTOR_RECOIL_RETURN_KNOCK_BACK = 1, /* fly back from the hit */
    ACTOR_RECOIL_RETURN_GLIDE_BACK = 2, /* glide back to the own tile */
    ACTOR_RECOIL_RETURN_SETTLE = 3, /* stop at the tile centre */
};

/* ActorRecord.action_phase while a monster is replaced by another one. */
enum ActorReplacementPhase {
    ACTOR_REPLACE_DELAY = 0, /* wait one frame */
    ACTOR_REPLACE_LOAD_IMAGES = 1, /* ask for the images */
    ACTOR_REPLACE_TURN_AND_WAIT = 2, /* Turn to face the camera and wait for the images to load. */
    ACTOR_REPLACE_TINT_VIEW = 3, /* tint the view */
    ACTOR_REPLACE_CREATE_OVERLAY = 4, /* create the overlay sprite */
    ACTOR_REPLACE_PLAY_OVERLAY = 5, /* play it, in some routines also remove the old actor */
    ACTOR_REPLACE_REMOVE_OLD = 6, /* remove the old actor */
    ACTOR_REPLACE_LOAD_NEW = 7, /* load the new one */
    ACTOR_REPLACE_FINISH = 8, /* remove the sequence */
};

/* ActorRecord.action_phase of ACTOR_STATE_ASLEEP and ACTOR_STATE_OUT_OF_MP. */
enum ActorRestPhase {
    ACTOR_REST_BEGIN = 0, /* Wait for the current animation to end unless offscreen. */
    ACTOR_REST_WAIT = 1, /* wait asleep or out of MP */
    ACTOR_REST_END = 2, /* end the rest with the last frames or a fade and give control back */
};

/* ActorRecord.action_phase of a familiar that hops from or to the player and grows or shrinks on the way. */
enum ActorScaledHopPhase {
    ACTOR_SCALED_HOP_BEGIN = 0, /* set the ticks and the scale step; a restored game goes straight to the end */
    ACTOR_SCALED_HOP_MOVE = 1, /* glide in an arc and change the scale */
    ACTOR_SCALED_HOP_DONE = 2, /* Report arrival, or hide the recalled familiar and mark shrinking complete. */
};

/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum ActorSpellPhase {
    ACTOR_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    ACTOR_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    /* Release the spell and finish the pose. Wait for the action slot to clear before returning control. */
    ACTOR_SPELL_FINISH = 2,
};

/* ActorRecord.action_phase of a removal in two phases. */
enum ActorShortDefeatPhase {
    ACTOR_SHORT_DEFEAT_WAIT = 0, /* wait for other actions, then start */
    ACTOR_SHORT_DEFEAT_REMOVE = 1, /* fade out or play the frames, then remove */
};

/* ActorRecord.action_phase of the attacks whose first phase winds up. */
enum ActorStagedAttackPhase {
    ACTOR_STAGED_ATTACK_WIND_UP = 0, /* wind up; off screen do the damage at once */
    ACTOR_STAGED_ATTACK_START = 1, /* start the attack */
    ACTOR_STAGED_ATTACK_STRIKE = 2, /* do the damage */
    ACTOR_STAGED_ATTACK_FINISH = 3, /* end the animation, spend MP, give control back */
};

/* ActorRecord.action_phase of the attacks that hold single frames by a count. */
enum ActorTimedAttackPhase {
    ACTOR_TIMED_ATTACK_BEGIN = 0, /* start the count; off screen do the damage at once and go to FINISH */
    ACTOR_TIMED_ATTACK_WIND_UP = 1, /* hold the first frame */
    ACTOR_TIMED_ATTACK_SWING = 2, /* Hold the next frame. Barong starts counting toward the strike immediately. */
    ACTOR_TIMED_ATTACK_STRIKE = 3, /* do the damage */
    ACTOR_TIMED_ATTACK_FINISH = 4, /* end the animation, spend MP, give control back */
};

/* ActorRecord.action_phase of ACTOR_STATE_SPELL for the monsters that play frames before they wait for the CD. */
enum ActorWindUpSpellPhase {
    ACTOR_WIND_UP_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    ACTOR_WIND_UP_SPELL_WIND_UP = 1, /* play the first frames */
    ACTOR_WIND_UP_SPELL_WAIT_CD = 2, /* wait until the CD queue is empty */
    /* Release the spell, finish the pose and return control once the action slot clears. */
    ACTOR_WIND_UP_SPELL_FINISH = 3,
};

/* Result of choose_creature_action_unless_blocked and select_creature_action_and_target. */
enum CreatureTurnChoice {
    TURN_CHOICE_BLOCKED = -1,
    TURN_CHOICE_WAIT = 0,
    TURN_CHOICE_ACT = 1,
    TURN_CHOICE_MOVE = 2,
    TURN_CHOICE_COMBINED = 3,
    TURN_CHOICE_HEAL = 4,
    TURN_CHOICE_SPECIAL = 5,
    TURN_CHOICE_SPECIAL_2 = 6,
};

#endif
