#include "common.h"
#include "engine/texture.h"
#include "engine/texture/sprite_resource_base_data.h"
#include "slus.h"
#include "engine/resource/resource_queue_input_buffer.h"

/* Passes the indexed slot, global pointer, and low 16 bits of value to queue_entity_resource_descriptor_pair. */
void queue_sprite_resource_slot_reads(int slot_index, int value) {
    queue_entity_resource_descriptor_pair(get_sprite_resource_slot_buffer(slot_index), sprite_resource_image_buffer,
                                          value);
}
