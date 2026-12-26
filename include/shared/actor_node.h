#ifndef SHARED_ACTOR_NODE_H
#define SHARED_ACTOR_NODE_H

#include "shared/entity.h"
#include "shared/object_node.h"

/* A node of the live actor list: the record of the actor follows the node header. */
typedef struct ActorNode {
    ObjectNodeHeader header;
    ActorRecord body;
} ActorNode;

#endif
