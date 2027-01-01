#include "engine/effect/cd_cue_effect_triggers.h"
#include "shared/object_flags.h"

#include "common.h"
#include "shared/audio_commands.h"
#include "shared/sound_volume.h"
#include "shared/pad_state.h"
#include "shared/object_node.h"

#include "slus.h"
#include "engine/effect.h"

enum {
    CUE_WAIT_STREAM = 0,
    CUE_TRIGGER_VISUALS = 1,
    CUE_SIGNAL_DEPARTURE = 2,
    CUE_SIGNAL_COLOR_FADE = 3,
    CUE_WAIT_CHILDREN = 4
};

/* Time the effects to CD playback and let Cross cancel them before the final wait. Request town entry once all
 * attached effects are accounted for. */
void run_cd_effects_and_enter_town(Controller *controller) {
    s32 scene_id;
    s32 spawn_xz;
    s32 spawn_y;
    GameWork *work = &g_game_work;

    controller->timer++;

    if (controller->state < CUE_WAIT_CHILDREN && (work->controller.pressed & PAD_CROSS)) {
        if (controller->staged_motion_node != NULL) {
            controller->staged_motion_node->flags |= NODE_REMOVE;
            controller->staged_motion_node = NULL;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->sine_motion_node != NULL) {
            controller->sine_motion_node->flags |= NODE_REMOVE;
            controller->sine_motion_node = NULL;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->fade_in_out_node != NULL) {
            controller->fade_in_out_node->flags |= NODE_REMOVE;
            controller->fade_in_out_node = NULL;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->color_fade_node != NULL) {
            controller->color_fade_node->flags |= NODE_REMOVE;
            controller->color_fade_node = NULL;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->cue_sequence_node != NULL) {
            mark_group_for_removal(controller->cue_sequence_node);
        }
        SD_Call(AUDIO_FADE_CD_FAST);
        controller->timer = 0;
        controller->state = CUE_WAIT_CHILDREN;
    }

    switch (controller->state) {
    case CUE_WAIT_STREAM:
        if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PLAYING) {
            return;
        }
        trigger_staged_motion_effect(controller->staged_motion_node);
        trigger_sine_motion_effect(controller->sine_motion_node);
        trigger_timed_animation_sequence(controller->cue_sequence_node);
        controller->timer = 0;
        controller->state++;
        return;
    case CUE_TRIGGER_VISUALS:
        if (controller->fade_in_out_node != NULL) {
            if (controller->script->tick != controller->timer) {
                return;
            }
            trigger_fade_in_out_effect(controller->fade_in_out_node);
            controller->script++;
            if (controller->script->tick != 0) {
                return;
            }
            controller->state++;
            return;
        }
        controller->state++;
        return;
    case CUE_SIGNAL_DEPARTURE:
        if (controller->timer != 0x1C09) {
            return;
        }
        trigger_staged_motion_effect(controller->staged_motion_node);
        trigger_sine_motion_effect(controller->sine_motion_node);
        controller->state++;
        return;
    case CUE_SIGNAL_COLOR_FADE:
        if (controller->timer != 0x1CCF) {
            return;
        }
        trigger_color_fade_effect(controller->color_fade_node);
        controller->timer = 0;
        controller->state++;
        return;
    case CUE_WAIT_CHILDREN:
        if (controller->attached != controller->finished) {
            return;
        }
        scene_id = SCENE_TOWN_ENTRY;
        spawn_xz = 0;
        spawn_y = spawn_xz;
        runtime_dispatch_state.entry_flags |= TOWN_ENTRY_FROM_DUNGEON;
        request_scene_state_with_parameters(scene_id, spawn_xz, spawn_y, spawn_xz,
                                            runtime_dispatch_state.entry_flags ^ TOWN_ENTRY_PLACE_MAP);
        NODE_SET_REMOVE(controller);
        object_removal_flags |= OBJECT_REMOVE_PENDING;
        return;
    default:
        if (controller->staged_motion_node != NULL) {
            controller->staged_motion_node->flags |= NODE_REMOVE;
            controller->staged_motion_node = NULL;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->sine_motion_node != NULL) {
            controller->sine_motion_node->flags |= NODE_REMOVE;
            controller->sine_motion_node = NULL;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->fade_in_out_node != NULL) {
            controller->fade_in_out_node->flags |= NODE_REMOVE;
            controller->fade_in_out_node = NULL;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->color_fade_node != NULL) {
            controller->color_fade_node->flags |= NODE_REMOVE;
            controller->color_fade_node = NULL;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->cue_sequence_node != NULL) {
            mark_group_for_removal(controller->cue_sequence_node);
        }
        if (controller->attached != controller->finished) {
            return;
        }
        SD_Call(AUDIO_FADE_CD_FAST);
        scene_id = SCENE_TOWN_ENTRY;
        spawn_xz = 0;
        spawn_y = spawn_xz;
    }
    runtime_dispatch_state.entry_flags |= TOWN_ENTRY_FROM_DUNGEON;
    request_scene_state_with_parameters(scene_id, spawn_xz, spawn_y, spawn_xz,
                                        runtime_dispatch_state.entry_flags ^ TOWN_ENTRY_PLACE_MAP);
    NODE_SET_REMOVE(controller);
    object_removal_flags |= OBJECT_REMOVE_PENDING;
}
