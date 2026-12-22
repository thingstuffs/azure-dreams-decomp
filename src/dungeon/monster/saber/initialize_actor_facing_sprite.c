#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/saber.h"
#include "engine/graphics.h"
#include "dungeon/actor/state_ids.h"

typedef struct S_80047784 S_80047784;


struct SpriteFrameState;

/* Initialize actor state and select the sprite frame for its facing angle. */
void initialize_actor_facing_sprite(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    sprite->frameTable = &D_80174E04;
    select_sprite_entry(sprite, *(VIEW_DIRECTION(actor->facing) + &D_80174E04), 0);
    body->height_offset.value = 0;
    position->velocity_z.v = 0;
    body->fall_ticks = 0;
}
