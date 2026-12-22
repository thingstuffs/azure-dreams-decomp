#ifndef ENGINE_NODE_REGISTRATION_H
#define ENGINE_NODE_REGISTRATION_H

#include "common.h"

struct ObjectNodeHeader;

s32 register_node(struct ObjectNodeHeader *node, s32 (*draw_callback)());

#endif
