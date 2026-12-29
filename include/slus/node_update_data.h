#ifndef SLUS_NODE_UPDATE_DATA_H
#define SLUS_NODE_UPDATE_DATA_H

#include "common.h"

/* Resident node update mode byte at 0x80080A86. */
extern u8 node_update_mode;

/* node_update_mode gates motion, view updates and map drawing during resource transitions. */
enum NodeUpdateMode {
    NODE_UPDATE_NORMAL = 0, /* Integrate motion, update the camera and render the map when present */
    NODE_UPDATE_TRANSITION = 1, /* Skip motion and map updates while a deferred resource transition is active */
};

#endif
