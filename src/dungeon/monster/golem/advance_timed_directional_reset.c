#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/monster/golem.h"
#include "dungeon/data.h"

typedef struct S_80047784 S_80047784;


struct SpriteFrameState;

/* Advance the timer and reset the state and directional sprite after 60 ticks. */
void advance_timed_directional_reset(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    body->action_data.halves.high++;
    if ((u32) ((s16)body->action_data.halves.high & 0xFFFF) >= 0x3DU) {
        u8 *direction_table = golem_frame_set_2;

        body->action_data.halves.high = 0x3C;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_callback.handler = 0;
        body->action_id = GOLEM_STATE_IDLE_POSE;
        body->action_phase = 0;
        sprite->frameTable = direction_table;
        select_sprite_entry(sprite, direction_table[VIEW_DIRECTION(actor->facing)], 0);
    }
}
