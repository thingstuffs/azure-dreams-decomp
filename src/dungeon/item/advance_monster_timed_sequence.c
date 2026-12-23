#include "common.h"
#include "dungeon/player/camera_depth_presets_data.h"
#include "dungeon/item.h"
#include "shared/game_state.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "engine/camera.h"
#include "slus.h"
#include "shared/action_log_codes.h"


/* Advances a timed sequence, following relative jumps and handling its end. */
ActionLogEntry *advance_monster_timed_sequence(void)
{
    ActionLog *state;
    ActionLogEntry *entry;
    u8 opcode;
    u16 elapsed_ticks;

    state = &GAME_STATE->log;
    entry = state->data + state->head.cursor;
    opcode = entry->action;

    if (opcode == 0) {
        if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
            state->head.flags |= LOG_SCRIPT_ENDED;
            return 0;
        }
        state->head.cursor = 0;
        state->head.flags &= LOG_SCRIPTED_SCENE | LOG_DEMO_FLOOR;
        bind_view_triplet_source(&view_reference_entity);
        g_game_work.view.slot[2].callback = 0;
        queue_view_slot(1);
        set_camera_targets(0, &dungeon_camera_targets.rotation, 8);
        return 0;
    }

    if (opcode == LOG_ACTION_JUMP_BACK) {
        state->head.repeat = 0;
        state->head.cursor += (s8)entry->payload;
        return advance_monster_timed_sequence();
    }

    if ((s8)entry->payload < 0 ||
        (elapsed_ticks = state->head.repeat + 1,
         state->head.repeat = elapsed_ticks,
         elapsed_ticks >= entry->payload)) {
        state->head.repeat = 0;
        state->head.cursor++;
    }
    return entry;
}
