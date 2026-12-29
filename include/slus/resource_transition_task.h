#ifndef INCLUDE_SLUS_RESOURCE_TRANSITION_TASK_H
#define INCLUDE_SLUS_RESOURCE_TRANSITION_TASK_H
struct ObjectNodeHeader;

#include "common.h"

struct ObjectNodeHeader *create_resource_transition_task(struct ObjectNodeHeader *owner);
struct ObjectNodeHeader *create_resource_transition_for_descriptor_check(struct ObjectNodeHeader *object);
struct ObjectNodeHeader *create_resource_transition_card(struct ObjectNodeHeader *object);

#endif
