#ifndef DUNGEON_MONSTER_TURN_DISPATCH_H
#define DUNGEON_MONSTER_TURN_DISPATCH_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Each group of monsters below shares a turn handler. Each monster's bank links its group's handler to that bank's
 * frame tables and moves. */

/* Ashra, Dragon, Ifrit, Maximum, Metal, Pulunpa: TURN_ACTION_SPECIAL attacks, as TURN_ACTION_ATTACK does; the turn
 * goes on after a level up. */
void dispatch_monster_actions_without_special(struct ActorRecord *body, struct ObjectPosition *position,
                                              struct SpriteFrameState *sprite, struct ActorRecord *actor);
/* Blume, Naplass, Stealth, Viper, Weadog: TURN_ACTION_SPECIAL starts the special move of that bank (Blume:
 * begin_blume_brainwash, Weadog: begin_weadog_throw). */
void dispatch_monster_actions_with_special(struct ActorRecord *body, struct ObjectPosition *position,
                                           struct SpriteFrameState *sprite, struct ActorRecord *actor);
/* Arachne, Block and Unicorn treat SPECIAL as ATTACK. If a level-up qualifies the monster for replacement, it waits
 * for dungeon activity to end before starting the replacement. */
void dispatch_monster_actions_without_special_wait_on_level_up(struct ActorRecord *body,
                                                               struct ObjectPosition *position,
                                                               struct SpriteFrameState *sprite,
                                                               struct ActorRecord *actor);

#endif
