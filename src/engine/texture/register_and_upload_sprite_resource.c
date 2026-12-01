#include "engine/texture/sprite_resources.h"
#include "common.h"
#include "slus.h"
#include "engine/texture/sprite_resource_base_data.h"
#include "engine/texture.h"

extern void *func_80047AB0(void *a0, s32 a1, s32 a2, s32 a3, void *a4);

/* Records an object's slot and type, with a separate handler for type 0x38. */
void *register_and_upload_sprite_resource(s32 object_type, void *object)
{
    void *lookup_object;
    u8 **resource_table;
    u8 **resources;
    s32 slot;
    s32 special_type = 0x38;

    if (object_type != special_type) {
        lookup_object = object;
        resource_table = &sprite_resource_base;
        resources = resource_table;
        slot = get_resource_block_index_from_address(lookup_object);
        (*(sprite_resource_slots + slot)).resource = object;
        (*(&sprite_resource_slots[slot])).id = object_type;
        return func_80047AB0(object, slot + 5,
                             ((slot * 3) + 0x1D2) << 6,
                             0xD, resources[0]);
    }
    return register_sprite_resource(special_type, object);
}
