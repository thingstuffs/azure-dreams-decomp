/* Allocation of a plain node body. */
#include "common.h"
#include "engine/resource.h"
#include "engine/texture.h"

#include "engine/scene/removal_counter.h"
#include "slus/gp_shared_8152c.h"
#include "shared/resource_queue_image_data.h"

/* Allocate a node and return its body, or NULL; no removal counter is set up. */
void *allocate_node_body(int value)
{
    return create_node_with_optional_removal_counter(0, 0, value);
}
