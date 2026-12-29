#include "common.h"
#include "engine/graphics.h"
#include "shared/timed_stream.h"
#include "slus/animation_tick_data.h"
#include "slus.h"

/* Advances the frame sequence and updates its output when the countdown expires. */
s32 advance_timed_tagged_stream(FrameState *stream)
{
    s32 status = -1;
    s32 ticks_left;
    FrameNode *node;
    FrameNode *timed_node;
    s32 duration_scale;

    if (stream->output != 0) {
        ticks_left = stream->countdown--;
        if (ticks_left <= 0) {
            node = stream->node;
            if (node->tag == 2) {
                stream->node = node + 1;
                status = 2;
            } else if (node->tag == 1) {
                stream->node = node->value;
                status = 1;
            } else if (node->tag == 0) {
                stream->node = node->value;
                status = 0;
            }

            node = stream->node;
            if (node->tag == 2) {
                *stream->output = node->value;
            } else {
                status = -2;
            }

            timed_node = stream->node;
            duration_scale = animation_tick_scale;
            stream->countdown = timed_node->duration / duration_scale;
        }
    }
    return status;
}

/* Start a timed stream at node: scale its duration by the animation tick rate and, when there is an
 * output word, write the node's value to it. */
void initialize_scaled_entry_cursor(FrameState *stream, FrameNode *node, void **output) {
    stream->node = node;
    stream->countdown = node->duration / animation_tick_scale;
    stream->output = output;
    if (output != 0) {
        *output = node->value;
    }
}
