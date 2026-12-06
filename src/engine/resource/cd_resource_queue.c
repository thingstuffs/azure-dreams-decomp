/* Resource descriptor queuing and creation of callback pairs with default arguments. */
#include "common.h"
#include "engine/resource.h"
#include "engine/texture.h"

#include "engine/scene/removal_counter.h"
#include "slus/gp_shared_8152c.h"

/* Forward the values with two leading zeros and return the allocated node. */
void *allocate_node_body(int value)
{
    int saved_value = value;
    return create_node_with_record_pair(0, 0, saved_value);
}


/* Fixed input buffers and the shared texture-result pointer. */
extern u8 resource_queue_input_buffer[0x10];
extern u8 resource_queue_image_buffer[0x10];


/* Registers callbacks for the fixed buffers and returns the result-pointer slot. */
void *queue_cd_resource(s32 id)
{
    queue_entity_resource_descriptor_pair(&resource_queue_input_buffer, &resource_queue_image_buffer, (u16)id);
    return &runtime_texture_resource_handle;
}
