/* Resource descriptor queuing and creation of callback pairs with default arguments. */
#include "common.h"
#include "engine/resource.h"
#include "engine/texture.h"

#include "engine/scene/removal_counter.h"
#include "slus/gp_shared_8152c.h"
#include "shared/resource_queue_image_data.h"

/* Forward the values with two leading zeros and return the allocated node. */
void *allocate_node_body(int value)
{
    return create_node_with_optional_removal_counter(0, 0, value);
}
