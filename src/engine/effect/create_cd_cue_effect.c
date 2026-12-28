#include "slus/jtbl_80052144.h"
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

/* The controller body follows the standard object-node header. */

/* Starts the credits cue from the CD and creates the controller of up to five visual effects that go with it. */
void create_cd_cue_effect(void)
{
    ObjectNodeHeader *node;
    Controller *slots;
    ObjectNodeHeader *slot0;
    ObjectNodeHeader *slot1;
    ObjectNodeHeader *slot2;
    ObjectNodeHeader *slot3;
    ObjectNodeHeader *slot4;

    node = allocate_flagged_object_node(0);
    if (node != 0) {
        slots = NODE_BODY(node);
        node->update_callback = run_cd_effects_and_enter_town;
        slots->state = 0;
        slots->timer = 0;
        slots->attached = 0;
        slots->finished = 0;
        slots->script = &cd_cue_effect_visual_data;
        slots->staged_motion_node = 0;
        slots->child1 = 0;
        slots->fade_in_out_node = 0;
        slots->child3 = 0;
        slots->cue_sequence_node = 0;
        sound_set_cd_cue_parameters(0, DISC_CREDITS_SOUND, CREDITS_SOUND_FROM, CREDITS_SOUND_TO);
        SD_Call(AUDIO_PLAY_CD_CUE);

        slot0 = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &node->next);
        if (slot0 != 0) {
            init_arc_motion_sprite(slot0, slots);
            slots->staged_motion_node = slot0;
            slots->attached++;
        }
        if (test_resident_bitmap_bit(F_qyun_misuteta) == 0) {
            slot1 = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &node->next);
            if (slot1 != 0) {
                init_orbit_motion_sprite(slot1, slots);
                slots->child1 = slot1;
                slots->attached++;
            }
        }
        slot2 = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &node->next);
        if (slot2 != 0) {
            init_fade_in_out_effect(slot2, slots);
            slots->fade_in_out_node = slot2;
            slots->attached++;
        }
        slot3 = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &node->next);
        if (slot3 != 0) {
            init_color_fade_effect(slot3, slots);
            slots->child3 = slot3;
            slots->attached++;
        }
        slot4 = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &node->next);
        if (slot4 != 0) {
            init_shaded_line_effect_sequence(slot4, slots);
            slots->cue_sequence_node = slot4;
            slots->attached++;
        }
    }
}
