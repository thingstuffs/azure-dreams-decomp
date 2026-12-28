#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"
#include "dungeon/monster/barong.h"
#include "dungeon/data.h"



/*
 * Copies Barong's turn counts into shared state and starts a directional action when the scaled
 * count and dungeon flags allow.
 */
void begin_barong_item_replacement(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *animation, ActorRecord *actor)
{
    ActorRecord *state_data;
    s32 data_page;
    u8 *direction_table;
    state_data = &barong_turn_probe_actor;
    /* turn_fraction..pending_turn_updates is one 8.8 halfword (see FamiliarRecord): copied as its two bytes */
    __builtin_memcpy(&state_data->creature.turn_fraction, &actor->creature.turn_fraction, 2);
    __builtin_memcpy(&state_data->creature.turn_speed, &actor->creature.turn_speed, sizeof(state_data->creature.turn_speed));
    advance_actor_turn_fraction(state_data);

    if (state_data->creature.pending_turn_updates != 0) {
        DungeonGlobalStatus *action_data;
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        action_data = &g_dungeon_status;
        if (!(action_data->flags & TURN_ACTORS_CHOOSE)) {
            direction_table = barong_action_23_direction_frames;
            body->action_id = BARONG_STATE_REPLACE_ITEM;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            body->action_timer = 0;

            animation->frameTable = direction_table;
            data_page = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(animation, direction_table[data_page & DIRECTION_MASK], 0);
            advance_status_timers(actor);
            actor->creature.pending_turn_updates -= 1;
            action_data->activity_counts.parts.pending_action_count += 1;
        }
    }
}
