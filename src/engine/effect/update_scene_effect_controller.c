#include "slus/jtbl_80052144.h"
#include "shared/object_flags.h"

#include "common.h"
#include "shared/audio_commands.h"
#include "shared/sound_volume.h"
#include "shared/pad_state.h"
#include "shared/object_node.h"

#include "slus.h"
#include "engine/effect.h"

/* Times child effects, cancels them on a skip flag, and requests the next scene after all children finish. */
void run_cd_effects_and_enter_town(Controller *controller)
{
    s32 notify_id;
    s32 zero;
    s32 third_zero;
    GameWork *work = &g_game_work;

    controller->timer++;

    if (controller->state < 4 && (work->pressed_buttons & PAD_CROSS)) {
        if (controller->staged_motion_node != 0) {
            controller->staged_motion_node->flags |= NODE_REMOVE;
            controller->staged_motion_node = 0;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->child1 != 0) {
            controller->child1->flags |= NODE_REMOVE;
            controller->child1 = 0;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->fade_in_out_node != 0) {
            controller->fade_in_out_node->flags |= NODE_REMOVE;
            controller->fade_in_out_node = 0;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->child3 != 0) {
            controller->child3->flags |= NODE_REMOVE;
            controller->child3 = 0;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->cue_sequence_node != 0) {
            mark_group_for_removal(controller->cue_sequence_node);
        }
        SD_Call(AUDIO_FADE_CD_FAST);
        controller->timer = 0;
        controller->state = 4;
    }

    switch (controller->state) {
    case 0:
        if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PLAYING) {
            return;
        }
        trigger_staged_motion_effect(controller->staged_motion_node);
        trigger_sine_motion_effect(controller->child1);
        trigger_timed_animation_sequence(controller->cue_sequence_node);
        controller->timer = 0;
        controller->state++;
        return;
    case 1:
        if (controller->fade_in_out_node != 0) {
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
    case 2:
        if (controller->timer != 0x1C09) {
            return;
        }
        trigger_staged_motion_effect(controller->staged_motion_node);
        trigger_sine_motion_effect(controller->child1);
        controller->state++;
        return;
    case 3:
        if (controller->timer != 0x1CCF) {
            return;
        }
        trigger_color_fade_effect(controller->child3);
        controller->timer = 0;
        controller->state++;
        return;
    case 4:
        if (controller->attached != controller->finished) {
            return;
        }
        notify_id = SCENE_TOWN_ENTRY;
        zero = 0;
        third_zero = zero;
        runtime_dispatch_state.entry_flags |= TOWN_ENTRY_FROM_DUNGEON;
        request_scene_state_with_parameters(notify_id, zero, third_zero, zero, runtime_dispatch_state.entry_flags ^ 1);
        {
            u16 *flags = &NODE_HEADER(controller)->flags;
            *flags |= NODE_REMOVE;
        }
        object_removal_flags |= OBJECT_REMOVE_PENDING;
        return;
    default:
        if (controller->staged_motion_node != 0) {
            controller->staged_motion_node->flags |= NODE_REMOVE;
            controller->staged_motion_node = 0;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->child1 != 0) {
            controller->child1->flags |= NODE_REMOVE;
            controller->child1 = 0;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->fade_in_out_node != 0) {
            controller->fade_in_out_node->flags |= NODE_REMOVE;
            controller->fade_in_out_node = 0;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->child3 != 0) {
            controller->child3->flags |= NODE_REMOVE;
            controller->child3 = 0;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->finished++;
        }
        if (controller->cue_sequence_node != 0) {
            mark_group_for_removal(controller->cue_sequence_node);
        }
        if (controller->attached != controller->finished) {
            return;
        }
        SD_Call(AUDIO_FADE_CD_FAST);
        notify_id = SCENE_TOWN_ENTRY;
        zero = 0;
        third_zero = zero;
    }
    runtime_dispatch_state.entry_flags |= TOWN_ENTRY_FROM_DUNGEON;
    request_scene_state_with_parameters(notify_id, zero, third_zero, zero, runtime_dispatch_state.entry_flags ^ 1);
    {
        u16 *flags = &NODE_HEADER(controller)->flags;
        *flags |= NODE_REMOVE;
    }
    object_removal_flags |= OBJECT_REMOVE_PENDING;
}
