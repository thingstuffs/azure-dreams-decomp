#ifndef SHARED_TIMED_STREAM_H
#define SHARED_TIMED_STREAM_H
#include "common.h"

/* One entry of a timed tagged stream: duration in ticks, then tag 2 = advance to the next entry,
 * 1 or 0 = jump to the entry addressed by value (advance_timed_tagged_stream).  value holds two kinds of
 * pointer: the entry to jump to (tags 0 and 1), or the display data written through the stream's output
 * (tag 2: a display part's handler or a display node's payload), so it stays void * (ruling 36). */
typedef struct FrameNode {
    u16 duration;
    s16 tag;
    void *value;
} FrameNode;

/* Running state of a timed tagged stream: ticks left on the current entry, the word that receives
 * each entry's value (word 0 of a 16-byte display part or node), and the current entry.
 * initialize_scaled_entry_cursor starts it. */
typedef struct FrameState {
    s32 countdown;
    void **output;
    FrameNode *node;
} FrameState;

#endif
