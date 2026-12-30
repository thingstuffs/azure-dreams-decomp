#include "common.h"
#include "engine/resource.h"
#include "engine/texture.h"

#include "engine/scene/removal_counter.h"
#include "engine/resource/resource_queue_input_buffer.h"
#include "shared/resource_queue_image_data.h"

/* Allocate a node and return its body, or NULL; no removal counter is set up. */
void *allocate_node_body(int value)
{
    return create_node_with_optional_removal_counter(0, 0, value);
}
