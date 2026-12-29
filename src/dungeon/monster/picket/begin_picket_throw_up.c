#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/monster/picket.h"
#include "dungeon/data.h"
struct SpriteFrameState;

/* Starts to throw up the carried item once no activity is pending. */
void begin_picket_throw_up(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *dungeon_status = &g_dungeon_status;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(dungeon_status->flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        entity->action_id = PICKET_STATE_THROW_UP;
        entity->action_callback.handler = 0;
        entity->action_phase = 0;
        SELECT_VIEW_FRAMES(sprite, picket_hurt_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        dungeon_status->activity_counts.parts.pending_action_count++;
    }
}
