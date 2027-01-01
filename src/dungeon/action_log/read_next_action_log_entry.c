#include "common.h"
#include "dungeon/player/camera_depth_presets_data.h"
#include "dungeon/item.h"
#include "shared/game_state.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "engine/camera.h"
#include "slus.h"
#include "shared/action_log_codes.h"

/* Returns the current entry of the action log, following repeats and relative jumps. At the end returns null: a
 * scripted scene is marked as ended, else log, view and camera go back to normal. */
ActionLogEntry *read_next_action_log_entry(void) {
    ActionLog *log;
    ActionLogEntry *entry;
    u8 opcode;
    u16 repeat_count;

    log = &GAME_STATE->log;
    entry = log->active_entries + log->head.cursor;
    opcode = entry->action;

    if (opcode == 0) {
        if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
            log->head.flags |= LOG_SCRIPT_ENDED;
            return NULL;
        }
        log->head.cursor = 0;
        log->head.flags &= LOG_SCRIPTED_SCENE | LOG_DEMO_FLOOR;
        bind_view_triplet_source(&view_reference_entity);
        g_game_work.view.slot[VIEW_SLOT_ROTATION].callback = NULL;
        queue_view_slot(CAMERA_PAIR_ROTATION);
        set_camera_targets(NULL, &dungeon_camera_targets.rotation, 8);
        return NULL;
    }

    if (opcode == LOG_ACTION_JUMP_BACK) {
        log->head.repeat = 0;
        log->head.cursor += (s8)entry->payload;
        return read_next_action_log_entry();
    }

    if ((s8)entry->payload < 0 ||
        (repeat_count = log->head.repeat + 1,
         log->head.repeat = repeat_count,
         repeat_count >= entry->payload)) {
        log->head.repeat = 0;
        log->head.cursor++;
    }
    return entry;
}
