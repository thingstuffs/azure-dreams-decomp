#ifndef DUNGEON_MONSTER_TURN_DISPATCH_H
#define DUNGEON_MONSTER_TURN_DISPATCH_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* The handlers of a monster's turn that several monsters have in common. Each stands in the bank of every monster
 * named here, linked to the frame tables and the moves of that bank. */

/* Ashra, Dragon, Ifrit, Maximum, Metal, Pulunpa: TURN_ACTION_SPECIAL attacks, as TURN_ACTION_ATTACK does; the turn
 * goes on after a level up. */
void dispatch_monster_actions_without_special(struct ActorRecord *body, struct ObjectPosition *position,
    struct SpriteFrameState *sprite, struct ActorRecord *actor);
/* Blume, Naplass, Stealth, Viper, Weadog: TURN_ACTION_SPECIAL starts the special move of that bank (Blume:
 * begin_blume_brainwash, Weadog: begin_weadog_throw). */
void dispatch_monster_actions_with_special(struct ActorRecord *body, struct ObjectPosition *position,
    struct SpriteFrameState *sprite, struct ActorRecord *actor);
/* Arachne, Block, Unicorn: TURN_ACTION_SPECIAL attacks, as TURN_ACTION_ATTACK does; after a level up the monster waits
 * for the activity of the dungeon to end. */
void dispatch_monster_actions_without_special_wait_on_level_up(struct ActorRecord *entity, struct ObjectPosition *position,
    struct SpriteFrameState *sprite, struct ActorRecord *actor);

#endif
