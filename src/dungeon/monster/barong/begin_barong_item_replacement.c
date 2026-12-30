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
void begin_barong_item_replacement(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                   ActorRecord *actor) {
    ActorRecord *probe_actor;
    s32 direction;
    u8 *direction_table;
    probe_actor = &barong_turn_probe_actor;
    /* turn_fraction..pending_turn_updates is one 8.8 halfword (see FamiliarRecord): copied as its two bytes */
    __builtin_memcpy(&probe_actor->creature.turn_fraction, &actor->creature.turn_fraction, 2);
    __builtin_memcpy(&probe_actor->creature.turn_speed, &actor->creature.turn_speed,
                     sizeof(probe_actor->creature.turn_speed));
    advance_actor_turn_fraction(probe_actor);

    if (probe_actor->creature.pending_turn_updates != 0) {
        DungeonGlobalStatus *dungeon_status;
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        dungeon_status = &g_dungeon_status;
        if (!(dungeon_status->flags & TURN_ACTORS_CHOOSE)) {
            direction_table = barong_action_23_direction_frames;
            body->action_id = BARONG_STATE_REPLACE_ITEM;
            body->action_callback.handler = NULL;
            body->action_phase = 0;
            body->action_timer = 0;

            sprite->frameTable = direction_table;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                        DIRECTION_SHIFT;
            select_sprite_entry(sprite, direction_table[direction & DIRECTION_MASK], 0);
            advance_status_timers(actor);
            actor->creature.pending_turn_updates -= 1;
            dungeon_status->activity_counts.parts.pending_action_count += 1;
        }
    }
}
