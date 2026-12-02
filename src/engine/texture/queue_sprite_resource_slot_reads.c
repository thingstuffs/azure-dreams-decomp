#include "common.h"
#include "engine/texture.h"
#include "engine/texture/sprite_resource_base_data.h"
#include "slus.h"

/* Already-matched callee (defined elsewhere): returns &sprite_resource_slot_buffers[a0]. */

extern void queue_entity_resource_descriptor_pair(void *a0, void *a1, unsigned short a2); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */


/* Passes the indexed slot, global pointer, and low 16 bits of value to queue_entity_resource_descriptor_pair. */
void queue_sprite_resource_slot_reads(int slot_index, int value)
{
    queue_entity_resource_descriptor_pair(get_sprite_resource_slot_buffer(slot_index), sprite_resource_base, (unsigned short)value);
}
