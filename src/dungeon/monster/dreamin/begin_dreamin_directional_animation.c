#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/dreamin.h"
#include "dungeon/actor/state_ids.h"


struct SpriteFrameState;

// Initializes state and configures the context from an eight-way direction lookup.
void begin_dreamin_directional_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    body->action_data.halves.low = 8;
    sprite->frameTable = dreamin_action_16_direction_frames;
    select_sprite_entry(sprite, dreamin_action_16_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
}
