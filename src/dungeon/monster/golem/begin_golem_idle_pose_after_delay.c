#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/monster/golem.h"
#include "dungeon/data.h"

struct SpriteFrameState;

/* Start Golem's idle pose and select its facing frames when the incremented counter reaches 61 or more. Leave the
 * counter at 60. */
void begin_golem_idle_pose_after_delay(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                       ActorRecord *actor) {
    body->action_data.halves.high++;
    if (body->action_data.halves.high >= 0x3DU) {
        u8 *direction_table = golem_reset_direction_frames;

        body->action_data.halves.high = 0x3C;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_callback.handler = NULL;
        body->action_id = GOLEM_STATE_IDLE_POSE;
        body->action_phase = 0;
        SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
    }
}
