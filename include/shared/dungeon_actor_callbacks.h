#ifndef SHARED_DUNGEON_ACTOR_CALLBACKS_H
#define SHARED_DUNGEON_ACTOR_CALLBACKS_H
/* The player's action handler (src/dungeon/player/input/handle_player_input.c). Callers store its
 * address in the actor action slot at +0x8C, which the actor update dispatchers call as
 * handler(body, position, sprite, body): it has the PlayerActionHandler shape. */
struct ActorRecord;
struct PlayerRecord;
struct ObjectPosition;
struct SpriteFrameState;
void handle_player_input(struct PlayerRecord *player, struct ObjectPosition *motion, struct SpriteFrameState *sprite,
                         struct ActorRecord *actor);
#endif
