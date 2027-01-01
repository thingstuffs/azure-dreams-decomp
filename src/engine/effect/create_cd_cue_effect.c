#include "engine/effect/cd_cue_effect_triggers.h"
#include "script_symbols.h"
#include "shared/object_node.h"
#include "common.h"
#include "engine/effect/data.h"
#include "engine/effect.h"
#include "engine/audio.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "engine/object.h"
#include "slus.h"
#include "shared/disc_layout.h"

/* Create the controller, queue the credits CD cue and attach up to five visual effects. */
void create_cd_cue_effect(void) {
    ObjectNodeHeader *node;
    Controller *controller;
    ObjectNodeHeader *slot0;
    ObjectNodeHeader *slot1;
    ObjectNodeHeader *slot2;
    ObjectNodeHeader *slot3;
    ObjectNodeHeader *sequence_node;

    node = alloc_flagged_object_node(0);
    if (node != NULL) {
        controller = NODE_BODY(node);
        node->update_callback = run_cd_effects_and_enter_town;
        controller->state = 0;
        controller->timer = 0;
        controller->attached = 0;
        controller->finished = 0;
        controller->script = cd_cue_effect_visual_data;
        controller->staged_motion_node = NULL;
        controller->sine_motion_node = NULL;
        controller->fade_in_out_node = NULL;
        controller->color_fade_node = NULL;
        controller->cue_sequence_node = NULL;
        sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, DISC_CREDITS_SOUND, CREDITS_SOUND_FROM, CREDITS_SOUND_TO);
        SD_Call(AUDIO_PLAY_CD_CUE);

        slot0 = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &node->next);
        if (slot0 != NULL) {
            init_arc_motion_sprite(slot0, controller);
            controller->staged_motion_node = slot0;
            controller->attached++;
        }
        if (test_resident_bitmap_bit(F_qyun_misuteta) == 0) {
            slot1 = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &node->next);
            if (slot1 != NULL) {
                init_orbit_motion_sprite(slot1, controller);
                controller->sine_motion_node = slot1;
                controller->attached++;
            }
        }
        slot2 = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &node->next);
        if (slot2 != NULL) {
            init_fade_in_out_effect(slot2, controller);
            controller->fade_in_out_node = slot2;
            controller->attached++;
        }
        slot3 = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &node->next);
        if (slot3 != NULL) {
            init_color_fade_effect(slot3, controller);
            controller->color_fade_node = slot3;
            controller->attached++;
        }
        sequence_node = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &node->next);
        if (sequence_node != NULL) {
            init_shaded_line_effect_sequence(sequence_node, controller);
            controller->cue_sequence_node = sequence_node;
            controller->attached++;
        }
    }
}
