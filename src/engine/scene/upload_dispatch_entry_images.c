#include "common.h"
#include "engine/scene.h"
#include "shared/runtime_dispatch.h"
#include "engine/scene/dispatch_image.h"

/* Passes the indexed entry's nested pointer to decode_and_upload_image_array if both pointers exist. */
void upload_dispatch_entry_images(u16 index) {
    DispatchResourceRecord *entry = &dispatch_resource_records[index];
    DispatchEntryHandlers *inner = entry->handlers;

    if (inner != 0) {
        DispatchImage *target = inner->images;

        if (target != 0) {
            decode_and_upload_image_array(target);
        }
    }
}
