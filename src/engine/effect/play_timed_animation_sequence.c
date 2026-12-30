#include "engine/effect/cd_sequence.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/effect.h"
#include "engine/graphics.h"
#include "slus/data.h"
#include "engine/effect/cd_cue_effect_triggers.h"

/* Trigger the cue sequence only while its callback owns this node. */
void trigger_timed_animation_sequence(ObjectNodeHeader *node)
{
    if (node->update_callback == play_timed_animation_sequence) {
        CdCueSequenceBody *sequence = NODE_BODY(node);

        sequence->trigger = CUE_SIGNAL_SET;
    }
}

/* Once triggered, shows pairs of text lines on their cue ticks; 400 ticks after the last cue, marks its 16 line
 * effects and itself for removal. */
void play_timed_animation_sequence(CdCueSequenceBody *sequence)
{
    s16 *state_ptr;
    s16 elapsed_ticks;
    s16 entity_slot;
    ObjectNodeHeader *entity;
    ObjectNodeHeader *anim_entity;
    ShadedLineEffectBody *anim;
    CdCueSequenceFrame *frame;
    s16 next_tick;
    int entity_index;
    s32 cleanup_flags;

    elapsed_ticks = ++sequence->timer;
    switch (sequence->state) {
    case 0:
        if (sequence->trigger != CUE_SIGNAL_CLEAR) {
            sequence->trigger = CUE_SIGNAL_CLEAR;
            sequence->timer = 0;
            sequence->state++;
        }
        break;

    case 1:
        if (sequence->frame->tick == elapsed_ticks) {
            do {
                entity_slot = (sequence->slot_index + 1) % 16;
                sequence->slot_index = entity_slot;
                anim_entity = sequence->children[entity_slot];
                anim = NODE_BODY(anim_entity);
                if (anim->activation_state == CUE_LINE_IDLE) {
                    anim->activation_state = CUE_LINE_REQUESTED;
                    anim->x = sequence->frame->x - 0x180;
                    anim->line_x = sequence->frame->x - 0x180;
                    anim->y = sequence->frame->y;
                    anim->line_width = (sequence->frame->line_units * 12) + 12;
                    clear_and_draw_paired_text_rows(sequence->slot_index, sequence->frame);
                }
                frame = sequence->frame;
                sequence->frame = frame + 1;
                next_tick = frame[1].tick;
                if (next_tick == 0) {
                    sequence->timer = 0;
                    sequence->state = (*(state_ptr = &sequence->state)) + 1;
                    return;
                }
            }
            while (next_tick == sequence->timer);
        }
        break;

    case 2:
        if (elapsed_ticks >= 0x190) {
            sequence->owner->cue_sequence_node = 0;
            sequence->owner->finished++;
            for (entity_index = 0; entity_index < 0x10; entity_index++) {
                entity = sequence->children[entity_index];
                cleanup_flags = object_flag_block_loop_alias | OBJECT_REMOVE_PENDING;
                object_flag_block_loop_alias = cleanup_flags;
                entity->flags |= NODE_REMOVE;
            }

            {
                u16 *flags = &NODE_HEADER(sequence)->flags;
                *flags |= NODE_REMOVE;
            }
            object_flag_block_tail_alias = cleanup_flags;
        }
        break;
    }
}
