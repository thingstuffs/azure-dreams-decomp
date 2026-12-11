#include "common.h"
#include "engine/scene.h"
#include "shared/runtime_dispatch.h"


extern void decode_and_upload_image_array(struct DispatchImage *images);

/* Passes the indexed entry's nested pointer to decode_and_upload_image_array if both pointers exist. */
void upload_dispatch_entry_images(u16 index) {
    s32 byte_offset = (s32)index * 3 * 4;
    DispatchResourceRecord *entry = (DispatchResourceRecord *)((u8 *)dispatch_resource_records + byte_offset);
    DispatchEntryHandlers *inner = entry->handlers;

    if (inner != 0) {
        struct DispatchImage *target = inner->images;

        if (target != 0) {
            decode_and_upload_image_array(target);
        }
    }
}
