#include "common.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor.h"
#include "dungeon/monster/troll.h"
/* Runs the shared actor defeat and removal sequence and returns its completion result. */
s32 update_troll_defeat_removal_slot_a(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) { return update_actor_defeat_removal(body, position, sprite, entity); }
