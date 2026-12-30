#ifndef ENGINE_NODE_ALLOCATION_H
#define ENGINE_NODE_ALLOCATION_H

#include "common.h"
#include "shared/object_node.h"

/* Object-pool allocation and list initialization. */
/* allocate_list_node.c */
ObjectNodeHeader *alloc_list_node(s32 flags, ObjectNodeHeader **list_head);

/* evict_node_and_allocate.c */
ObjectNodeHeader *evict_node_and_allocate(s32 allocation_flags, ObjectNodeHeader **list_head);

/* initialize_runtime_node_storage.c */
/* The caller owns the node's storage. */
ObjectNodeHeader *init_runtime_node_storage(s32 node_flags, ObjectNodeHeader *storage, s16 word_count,
                                            ObjectNodeHeader **list_head);

#endif
