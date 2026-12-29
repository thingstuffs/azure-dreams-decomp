#ifndef ENGINE_SCENE_REMOVAL_COUNTER_H
#define ENGINE_SCENE_REMOVAL_COUNTER_H

#include "common.h"

/* The installed update (update_node_removal_counter) first tests the value watched_value points to, then decrements
 * count. The factory writes both through the node's +8 slot. */
typedef struct NodeRemovalCounter {
    s32 count;
    s32 *watched_value;
} NodeRemovalCounter;

void *create_node_with_optional_removal_counter(s32 *watched_value, s32 initial_count, unsigned long unused_value);

#endif
