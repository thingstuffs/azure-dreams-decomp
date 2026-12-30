#ifndef DUNGEON_MONSTER_KEWNE_UNCACHED_H
#define DUNGEON_MONSTER_KEWNE_UNCACHED_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* First-floor tutorial flags record lessons queued by location, player actions or inventory and suppress them on
 * later passes. */
enum KewneExplanation {
    KEWNE_TOLD_RUN = 2, /* running */
    KEWNE_TOLD_TURN = 4, /* turning on the spot */
    KEWNE_TOLD_EQUIP = 0x10, /* putting on weapons and armour, when the player has a Copper Sword */
    KEWNE_TOLD_LIFT = 0x20, /* lifting, putting down and throwing */
    KEWNE_TOLD_TRAPS = 0x40,
    KEWNE_TOLD_EGG = 0x80, /* hatching, when the player has a Pulunpa egg */
    KEWNE_TOLD_BALL = 0x100, /* magic balls, when the player has a Fire Ball */
    KEWNE_TOLD_ABILITIES = 0x200, /* the three abilities of a familiar */
    KEWNE_TOLD_HEIGHT = 0x400, /* attacks from above */
    KEWNE_TOLD_CAMERA = 0x800,
    KEWNE_TOLD_MAP = 0x1000,
    KEWNE_TOLD_FOOD = 0x2000, /* how a familiar gets HP and MP back */
    KEWNE_TOLD_WAIT = 0x4000, /* resting */
    KEWNE_TOLD_COMMANDS = 0x8000, /* the AI command and orders for one turn */
    KEWNE_TOLD_ATTACK = 0x10000, /* at most three tiles from the Pulunpa on each axis */
    KEWNE_PULUNPA_AWAKE = 0x20000 /* the player came to the passage: the Pulunpa behind it is no longer kept asleep */
};

enum KewneTalkState {
    KEWNE_TALK_NONE = 0,
    KEWNE_TALK_RUNS = 1,
    KEWNE_TALK_FACES_PLAYER = 2, /* Kewne turns to the player; the player turns to Kewne only in ACTOR_STATE_NO_OP */
    KEWNE_TALK_ENDS = 3 /* tries to go to a free tile again */
};

struct ObjectNodeHeader;

void update_kewne_uncached_trail_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor);
void update_kewne_uncached_ellipse_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                          ActorRecord *actor);

void update_kewne_uncached_lunge_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor);
void update_kewne_uncached_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);

extern u8 kewne_uncached_ellipse_attack_rise_direction_frames[8];
extern u8 kewne_uncached_ellipse_attack_strike_direction_frames[8];
extern u8 kewne_uncached_lunge_attack_direction_frames[];
extern u8 kewne_uncached_trail_attack_leap_direction_frames[];
extern u8 kewne_uncached_trail_attack_recover_direction_frames[];
extern u8 kewne_uncached_trail_attack_strike_direction_frames[];

extern u8 kewne_uncached_turn_direction_frames[];
extern u8 kewne_uncached_hurt_direction_frames[];
extern u8 kewne_uncached_sleep_direction_frames[];
extern u8 kewne_uncached_spell_direction_frames[];
extern u8 kewne_uncached_turn_direction_frames[];

extern u8 kewne_uncached_idle_direction_frames[16];
void update_carried_kewne_uncached(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *,
                                   struct ActorRecord *);

#endif
